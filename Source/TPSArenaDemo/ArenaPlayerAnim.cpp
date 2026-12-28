#include "ArenaPlayerAnim.h"
#include "ArenaTraversal.h"
#include "Components/SkeletalMeshComponent.h"
#include "TPSArenaCharacter.h"
#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "TwoBoneIK.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "UObject/ConstructorHelpers.h"

UArenaPlayerAnim::UArenaPlayerAnim()
{
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Equip(TEXT("/Game/Art/Player/A_PlayerEquip"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Reload(TEXT("/Game/Art/Player/A_PlayerReload"));
    EquipClip = Equip.Object;
    ReloadClip = Reload.Object;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Vault(TEXT("/Game/Art/Player/A_PlayerVault"));
    VaultClip = Vault.Object;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Falling(TEXT("/Game/Art/Player/A_PlayerFall"));
    FallClip = Falling.Object;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> CatchAsset(TEXT("/Game/Art/Player/A_PlayerCatch"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> HangAsset(TEXT("/Game/Art/Player/A_PlayerHang"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> ShimmyAsset(TEXT("/Game/Art/Player/A_PlayerShimmy"));
    static ConstructorHelpers::FObjectFinder<UAnimSequence> PullAsset(TEXT("/Game/Art/Player/A_PlayerPullUp"));
    CatchClip = CatchAsset.Object;
    HangClip = HangAsset.Object;
    ShimmyClip = ShimmyAsset.Object;
    PullUpClip = PullAsset.Object;
}

// 游戏线程先读出移动和瞄准状态，动画求值时只用这份快照。
struct FPlayerPoseProxy final : FAnimInstanceProxy
{
    using FAnimInstanceProxy::FAnimInstanceProxy;
    float Time = 0, Phase = 0, Pitch = 0, Fall = 0, Kick = 0;
    FVector Move = FVector::ZeroVector;
    float Duck = 0, Reach = 0, Air = 0;
    uint8 Action = 0;
    FVector Start = FVector::ZeroVector;
    float Press = 0, Tuck = 0, Trail = 0, Twist = 0, Land = 0;
    float Elbow = 0, Catch = 0, LandTime = 1;
    FVector LastLocation = FVector::ZeroVector, Offset = FVector::ZeroVector;
    bool bWasAirborne = false;
    FVector Palm[2]{}, AcrossWall = FVector::RightVector;
    float Grip[2]{}, Shimmy = 0, HandLift = 0;
    FVector LastAnchor = FVector::ZeroVector;
    FVector Ankle[2]{};
    float Brace[2]{};
    FVector FloorUp[2]{FVector::UpVector,FVector::UpVector};
    FVector PalmUp[2]{FVector::UpVector,FVector::UpVector}, PlantPoint[2]{};
    float FloorZ[2]{}, GroundIK[2]{}, HipDrop = 0;
    bool bHandPlanted[2]{};
    UAnimSequence* VaultClip = nullptr; // 由 UArenaPlayerAnim 持有。
    float VaultFrame = 0, VaultWeight = 0;
    UAnimSequence* FallClip = nullptr;
    UAnimSequence* WeaponClip = nullptr;
    float WeaponTime = 0, WeaponWeight = 0;
    float FallTime = 0, FallWeight = 0;
    UAnimSequence *Grab = nullptr, *Hold = nullptr, *Traverse = nullptr, *Pull = nullptr;
    float LedgeWeight = 0, GrabPhase = 0, PullPhase = 0, PullWeight = 0;

    virtual void PreUpdate(UAnimInstance* Instance, float Dt) override
    {
        FAnimInstanceProxy::PreUpdate(Instance, Dt);
        const auto* Player = Cast<ATPSArenaCharacter>(Instance->TryGetPawnOwner());
        if (!Player) return;
        Time += Dt;
        const FVector Local = Player->GetActorRotation().UnrotateVector(Player->GetVelocity());
        Move = FMath::VInterpTo(Move, Local.GetClampedToMaxSize2D(650) / 650., Dt, 14);
        Phase = FMath::Fmod(Phase + Dt * 13.f * float(Move.Size2D()), 2.f * PI);
        Pitch = FMath::Clamp(FRotator::NormalizeAxis(Player->GetBaseAimRotation().Pitch), -55.f, 55.f);
        Kick = Player->GetWeaponKick();
        const auto* Motion = Player->GetCharacterMovement();
        Duck = FMath::FInterpTo(Duck, Player->bIsCrouched ? 1.f : 0.f, Dt, 16);
        auto Blend = [Dt](float& Value, float Goal, float Rate)
        {
            Value += (Goal-Value)*(1.f-FMath::Exp(-Rate*Dt));
        };
        Blend(Reach, Motion->MovementMode == MOVE_Custom ? 1.f : 0.f, 14);
        Blend(Air, Motion->IsFalling() ? 1.f-Reach : 0.f, 12);
        // 用角色的实际位移推算动作进度，远端角色也一样。
        const uint8 NextAction = Motion->MovementMode == MOVE_Custom ? Motion->CustomMovementMode : 0;
        if (NextAction != Action)
        {
            Action = NextAction;
            Start = Player->GetActorLocation();
        }
        // 翻过边缘时只平滑模型的轨迹，胶囊体仍按原路径移动。
        const FVector Delta = Player->GetActorLocation() - LastLocation;
        LastLocation = Player->GetActorLocation();
        if (Action && Delta.SizeSquared() < 10000)
            Offset -= Player->GetMesh()->GetComponentQuat().UnrotateVector(Delta);
        Offset = (Offset * FMath::Exp(-Dt * (Action ? 19.f : 24.f))).GetClampedToMaxSize(21);
        const bool bVaulting = Action == UArenaTraversal::Vault;
        const bool bMidMount = Action == UArenaTraversal::MidMount;
        const bool bMounting = bMidMount || Action == UArenaTraversal::LowMount;
        const bool bCrossing = bVaulting || bMounting;
        const bool bClimbing = Action == UArenaTraversal::Climb;
        const auto* Wall = CastChecked<UArenaTraversal>(Motion);
        const auto* Anim = CastChecked<UArenaPlayerAnim>(Instance);
        WeaponClip = Player->IsReloading() ? Anim->ReloadClip : Anim->EquipClip;
        // 举枪动画共 50 帧，第 40 帧已进入持枪姿势。
        WeaponTime = Player->WeaponPhase() * (Player->IsReloading() ? 1.f : .8f);
        WeaponWeight = Action ? 0.f : Player->WeaponBlend()*(1.f-Reach);
        VaultClip = Anim->VaultClip;
        FallClip = Anim->FallClip;
        Grab = Anim->CatchClip;
        Hold = Anim->HangClip;
        Traverse = Anim->ShimmyClip;
        Pull = Anim->PullUpClip;
        const bool bDescending = Motion->IsFalling() && Local.Z < -25 && Player->IsAlive();
        Blend(FallWeight, bDescending ? 1.f : 0.f, 14);
        if (bDescending && FallClip)
            FallTime = FMath::Fmod(FallTime+Dt, FallClip->GetPlayLength());
        else if (FallWeight < .01f) FallTime = 0;
        if (bCrossing && VaultClip)
        {
            // 用 PhysCustom 的上升和前移距离对齐原地动画。
            const FVector Travel = LastLocation - Start;
            const float Height = FMath::Max(1.f, float(Wall->Edge.Z-Start.Z)+94.f);
            const float Distance = FMath::Max(1.f, float((Wall->Edge-Wall->Normal*Wall->CrossingDistance()-Start).Size2D()));
            const float Apex = bMidMount ? 18.f : 13.f;
            VaultFrame = FMath::Lerp(2.f,Apex,FMath::Clamp(float(Travel.Z)/Height,0.f,1.f))
                           + ((bMounting ? 32.f : 37.f)-Apex)*FMath::Clamp(float(Travel.Size2D())/Distance,0.f,1.f);
        }
        else if (VaultWeight > .001f)
            VaultFrame = FMath::Min(61.f,VaultFrame+Dt*34);
        // 落在宽平台上时，提前切回站姿，跳过结尾的腾空动作。
        const float ExitBlend = bMounting ? FMath::SmoothStep(23.f,32.f,VaultFrame) : 0.f;
        Blend(VaultWeight, bCrossing && VaultClip ? 1.f-ExitBlend : 0.f, bCrossing ? 25.f : 12.f);
        const FTransform Mesh = Player->GetMesh()->GetComponentTransform();
        const FVector Right = FVector::CrossProduct(Wall->Normal, FVector::UpVector);
        const bool bHanging = Action == UArenaTraversal::Hang;
        const FVector HangPoint = Wall->EdgeAt(LastLocation) + Wall->Normal*(Player->GetSimpleCollisionRadius()+4) - FVector::UpVector*58;
        if (bHanging)
        {
            GrabPhase = 1-FMath::Clamp(float(FVector::Dist(LastLocation,HangPoint)) /
                FMath::Max(1.f,float(FVector::Dist(Start,HangPoint))),0.f,1.f);
            PullPhase = 0;
        }
        if (bClimbing)
        {
            GrabPhase = 1;
            const FVector Travel = LastLocation-Start;
            const float Rise = FMath::Max(1.f,float(Wall->Edge.Z-Start.Z+Player->GetSimpleCollisionHalfHeight()+6));
            const float Over = FMath::Max(1.f,float((Wall->Edge-Wall->Normal*Wall->CrossingDistance()-Start).Size2D()));
            PullPhase = .62f*FMath::Clamp(float(Travel.Z)/Rise,0.f,1.f)
                + .38f*FMath::Clamp(float(Travel.Size2D())/Over,0.f,1.f);
        }
        Blend(LedgeWeight, bHanging || bClimbing ? 1.f : 0.f, 21);
        if (bHanging || bClimbing) Blend(PullWeight, bClimbing ? 1.f : 0.f, 28);
        // 远端模型和胶囊体的位置可能因网络平滑而不同。
        const FVector Anchor = Wall->EdgeAt(Mesh.GetLocation());
        const float Slide = bHanging && GrabPhase>.95f ? FVector::DotProduct(Anchor-LastAnchor, Right) : 0;
        LastAnchor = Anchor;
        if (bHanging) Shimmy = FVector::DotProduct(Anchor-Wall->Edge, Right)*PI/26.f;
        Blend(HandLift, FMath::Min(1.f, FMath::Abs(Slide)/FMath::Max(.01f, Dt*95)), 18);
        if (Action) AcrossWall = Mesh.InverseTransformVectorNoScale(-Wall->Normal);
        // 射线检测放在游戏线程，IK 目标统一转到模型空间。
        const bool bGrounded = Player->IsAlive() && Motion->IsMovingOnGround() && !Action;
        const FVector Up = FVector::UpVector;
        const double BaseZ = LastLocation.Z-Player->GetSimpleCollisionHalfHeight();
        float LowerStep = 0;
        FCollisionQueryParams GroundQuery(SCENE_QUERY_STAT(ArenaStep),false,Player);
        for (int i=0; i<2; ++i)
        {
            const float Side = i ? 1.f : -1.f;
            bool bFootSupported = false;
            if (bGrounded)
            {
                // 脚跟和脚尖分开探测，避免鞋底穿过台阶。
                FVector Heel = Player->GetMesh()->GetSocketLocation(i ? TEXT("R_Foot") : TEXT("L_Foot"));
                Heel.Z = BaseZ;
                const FVector Range = Up*(Motion->MaxStepHeight+6);
                FHitResult Floor;
                for (const FVector& Point : {Heel, Heel+Player->GetActorForwardVector()*14})
                {
                    FHitResult StepHit;
                    if (Player->GetWorld()->LineTraceSingleByChannel(StepHit,Point+Range,Point-Range,
                        ECC_Visibility,GroundQuery) && !StepHit.bStartPenetrating && Motion->IsWalkable(StepHit)
                        && (!bFootSupported || StepHit.ImpactPoint.Z > Floor.ImpactPoint.Z+5))
                    {
                        Floor = StepHit;
                        bFootSupported = true;
                    }
                }
                if (bFootSupported)
                {
                    const float Z = Mesh.InverseTransformPosition(Floor.ImpactPoint).Z;
                    Blend(FloorZ[i], Z, Z>FloorZ[i] ? 35.f : 19.f);
                    FloorUp[i] = FMath::VInterpTo(FloorUp[i],Mesh.InverseTransformVectorNoScale(Floor.ImpactNormal),Dt,18).GetSafeNormal();
                    LowerStep = FMath::Min(LowerStep,FloorZ[i]+2.f);
                }
            }
            Blend(GroundIK[i],bFootSupported ? 1.f : 0.f,24);
            const float Swing = Side*HandLift*FMath::Sin(Shimmy)*8;
            const FVector Probe = Anchor - Wall->Normal*5 + Right*(Side*17+Swing);
            FHitResult Hit;
            const bool bHandContact = Action && !Right.IsNearlyZero() &&
                Player->GetWorld()->LineTraceSingleByChannel(Hit, Probe+Up*12, Probe-Up*12, ECC_WorldStatic,
                    FCollisionQueryParams(SCENE_QUERY_STAT(PalmContact),false,Player)) && Hit.ImpactNormal.Z>.85;
            const float Lift = HandLift*FMath::Max(0.f,Side*FMath::Cos(Shimmy));
            if (bHandContact)
            {
                const bool bLockHand = bHanging && GrabPhase>.95f && Lift<.08f;
                if (!bLockHand || !bHandPlanted[i] || FVector::DistSquared(PlantPoint[i],Hit.ImpactPoint)>144)
                    PlantPoint[i] = Hit.ImpactPoint;
                bHandPlanted[i] = bLockHand;
                PalmUp[i] = Mesh.InverseTransformVectorNoScale(Hit.ImpactNormal);
                Palm[i] = Mesh.InverseTransformPosition(PlantPoint[i]+Hit.ImpactNormal*(4+5*Lift));
            }
            else bHandPlanted[i] = false;
            float GripWeight = 1.f;
            if (bCrossing && VaultClip)
            {
                // 中攀用双手支撑，VaultOver 只用右手。
                const float HandWeight = bMidMount ? 1.f : float(i);
                GripWeight = HandWeight * FMath::SmoothStep(7.f, 12.f, VaultFrame)
                    * (1.f - FMath::SmoothStep(21.f, 25.f, VaultFrame));
            }
            else if (bHanging)
            {
                GripWeight = FMath::SmoothStep(.35f, .83f, GrabPhase);
            }
            else if (bClimbing)
            {
                const float ReleaseDelay = i * .08f;
                GripWeight = 1.f - FMath::SmoothStep(.42f + ReleaseDelay, .75f + ReleaseDelay, PullPhase);
            }
            Blend(Grip[i], bHandContact ? GripWeight : 0.f, 32);

            // 横移时交替移动对侧手脚，向上攀爬时先抬前脚。
            const float Step = HandLift*FMath::Max(0.f,-Side*FMath::Cos(Shimmy));
            const float Height = Wall->Edge.Z - LastLocation.Z;
            const float Push = bClimbing ? FMath::SmoothStep(0.f,80.f,58.f-Height-i*24.f) : 0.f;
            const FVector Foot = Anchor + Right*(Side*19-Swing) - Up*(119+Side*6-Step*9-Push*63);
            const bool bFootBraced = (bClimbing || bHanging) && !Right.IsNearlyZero() &&
                Player->GetWorld()->LineTraceSingleByChannel(Hit, Foot+Wall->Normal*48, Foot-Wall->Normal*10,
                    ECC_WorldStatic, FCollisionQueryParams(SCENE_QUERY_STAT(FootContact),false,Player)) &&
                FVector::DotProduct(Hit.ImpactNormal,Wall->Normal)>.95;
            float FootWeight = 0.f;
            if (bFootBraced)
            {
                Ankle[i] = Mesh.InverseTransformPosition(Hit.ImpactPoint + Hit.ImpactNormal * (16 + Step * 7));
                FootWeight = FMath::SmoothStep(-78.f, -15.f, Height - i * 18.f + 18.f);
                if (bHanging) FootWeight *= FMath::SmoothStep(.55f, 1.f, GrabPhase);
            }
            Blend(Brace[i], FootWeight, 26);
        }
        Blend(HipDrop,FMath::Max(-32.f,LowerStep),16);
        const FVector Travel = Player->GetActorLocation() - Start;
        const float Rise = FMath::Clamp(float(Travel.Z)/(bClimbing ? 150.f : 95.f), 0.f, 1.f);
        const float Across = FMath::Clamp(float(Travel.Size2D())/(bClimbing ? 100.f : 185.f), 0.f, 1.f);
        const float Progress = (bVaulting || bClimbing) ? FMath::Lerp(Rise, 1.f+Across, Across) : 0.f;
        auto Pulse = [Progress](float Begin, float Peak, float End)
        {
            return FMath::SmoothStep(Begin,Peak,Progress)*(1-FMath::SmoothStep(Peak,End,Progress));
        };
        Blend(Catch, bHanging ? 1.f : 0.f, 16);
        Blend(Elbow, Pulse(0,.43f,1.13f), 23);
        Blend(Press, Pulse(0,bVaulting ? .45f : .83f,1.86f), 20);
        Blend(Tuck, Pulse(.12f,.97f,1.91f), 22);
        Blend(Trail, Pulse(.48f,1.22f,2.f), 20);
        Blend(Twist, bVaulting ? Pulse(.26f,1.06f,1.95f) : 0.f, 18);
        LandTime = bWasAirborne && Motion->IsMovingOnGround() ? 0.f : LandTime+Dt;
        Land = FMath::SmoothStep(0.f,.085f,LandTime)*(1-FMath::SmoothStep(.085f,.34f,LandTime));
        bWasAirborne = Motion->IsFalling() || bCrossing || bClimbing;
        Pitch *= 1-Reach;
        Fall = Player->IsAlive() ? 0 : FMath::Min(1.f, Fall + Dt * 1.65f);
    }

    virtual bool Evaluate(FPoseContext& Output) override
    {
        Output.ResetToRefPose();
        auto& Pose = Output.Pose;
        const auto& Bones = Pose.GetBoneContainer();
        const float Speed = Move.Size2D()*(1-Reach);
        const float Step = FMath::Sin(Phase);
        const float Drop = FMath::SmoothStep(0.f, 1.f, Fall);
        // 导出骨骼共用一套坐标轴，模型的 +Y 朝前，+X 朝左。
        const FQuat Basis = Pose[FCompactPoseBoneIndex(0)].GetRotation();
        auto Rotate = [&](FName Name, float X, float Y = 0.f, float Z = 0.f)
        {
            const int32 Index = Bones.GetPoseBoneIndexForBoneName(Name);
            if (Index == INDEX_NONE) return;
            const auto Id = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Index));
            if (Id.GetInt() < 0) return;
            const FQuat Delta = FRotator(Y,Z,-X).Quaternion();
            auto& Bone = Pose[Id];
            Bone.SetRotation((Bone.GetRotation() * Basis.Inverse() * Delta * Basis).GetNormalized());
        };
        auto& Root = Pose[FCompactPoseBoneIndex(0)];
        Root.AddToTranslation(Offset + FVector(Twist*7, Press*10, -Elbow*5));
        Root.AddToTranslation(FVector(0,0,-Speed * (4 + 3 * FMath::Cos(2*Phase)) + Drop * 14 - Duck*41 - Land*9 - Tuck*26));
        Root.SetRotation(FQuat(FVector::ForwardVector, -Drop * PI * .5f) * Basis);
        for (int Side : {-1,1})
        {
            const float Knee = Side>0 ? Tuck : Trail;
            const float Flex = Speed * (9 + 57 * FMath::Max(0.f, Side * FMath::Cos(Phase)))
                + Duck*105 + Air*(42+Side*17) + Reach*32 + Knee*(65+Side*15) + Land*48;
            Rotate(Side>0 ? TEXT("L_Thigh") : TEXT("R_Thigh"), 34*Step*Side*Move.X*(1-Reach) + .48f*Flex
                   + Knee*(26+Side*18), -24*Step*Side*Move.Y*(1-Reach) + Twist*26, 0);
            Rotate(Side>0 ? TEXT("L_Shin") : TEXT("R_Shin"), -Flex);
            Rotate(Side>0 ? TEXT("L_Foot") : TEXT("R_Foot"), .42f*Flex);
            Rotate(Side>0 ? TEXT("L_Tail") : TEXT("R_Tail"), -Speed*(18+6*Step)-.42f*Pitch, Side*3*FMath::Sin(Time*3));
        }
        // 上半身保持双手持枪，腿部单独摆动。
        Rotate(TEXT("Spine"), Pitch*.68f + Kick*3 + .7f*FMath::Sin(Time*2) - Duck*18
               - Press*42 - Land*12, Twist*14, Twist*22);
        Rotate(TEXT("Head"), Pitch*.25f + Press*26 + Land*8, 0, -Twist*16);
        Rotate(TEXT("L_Upper"), Pitch*.32f + Duck*18 + Catch*42 - Press*8 + Elbow*12, 0, -Reach*28);
        Rotate(TEXT("R_Upper"), Pitch*.32f + Duck*18 + Catch*55 - Press*14 + Twist*36 + Elbow*16);
        Rotate(TEXT("L_Lower"), Elbow*36 - Tuck*14);
        Rotate(TEXT("R_Lower"), Elbow*40 - Trail*15 + Twist*18);
        // 没指定骨骼时混合全身，只有翻越动作会更新根骨偏移。
        auto Layer = [&](UAnimSequence* Seq, double Seconds, float Alpha,
                         std::initializer_list<FName> Mask = {}, bool bIncludeRoot = false)
        {
            if (!Seq || Alpha < .001f) return;
            FPoseContext Sample(Output);
            Sample.ResetToRefPose();
            FAnimationPoseData Data(Sample);
            Seq->GetAnimationPose(Data, FAnimExtractContext(Seconds));
            if (Mask.size())
            {
                for (FName Name : Mask)
                {
                    const auto Id = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Name)));
                    if (Id.GetInt() >= 0) Pose[Id].BlendWith(Sample.Pose[Id], Alpha);
                }
                return;
            }
            if (bIncludeRoot) Sample.Pose[FCompactPoseBoneIndex(0)].AddToTranslation(Offset);
            for (const auto Bone : Pose.ForEachBoneIndex())
                if (bIncludeRoot || Bone.GetInt()!=0) Pose[Bone].BlendWith(Sample.Pose[Bone], Alpha);
        };
        if (WeaponClip && WeaponWeight > .001f)
            Layer(WeaponClip, double(WeaponTime)*WeaponClip->GetPlayLength(), WeaponWeight,
                  {TEXT("Spine"),TEXT("Head"),TEXT("L_Upper"),TEXT("L_Lower"),TEXT("L_Hand"),
                   TEXT("R_Upper"),TEXT("R_Lower"),TEXT("R_Hand")});
        if (VaultWeight > .001f) Layer(VaultClip, double(VaultFrame)/30.0, VaultWeight, {}, true);
        if (LedgeWeight > .001f && Grab && Hold && Traverse && Pull)
        {
            auto Ledge = [&](UAnimSequence* Seq, float Phase01, float Alpha)
            {
                Layer(Seq, double(Phase01)*Seq->GetPlayLength(), Alpha);
            };
            const float Held = FMath::SmoothStep(.78f,1.f,GrabPhase);
            Ledge(Grab,GrabPhase,LedgeWeight*(1-Held));
            Ledge(Hold,FMath::Frac(Time/Hold->GetPlayLength()),LedgeWeight*Held*(1-PullWeight));
            const float Cycle = Shimmy/(2*PI);
            Ledge(Traverse,Cycle-FMath::FloorToFloat(Cycle),LedgeWeight*Held*HandLift*(1-PullWeight));
            Ledge(Pull,PullPhase,LedgeWeight*PullWeight);
        }
        if (FallClip && FallWeight > .001f)
            Layer(FallClip, FallTime, FallWeight, {TEXT("L_Thigh"),TEXT("L_Shin"),TEXT("L_Foot"),
                                                   TEXT("R_Thigh"),TEXT("R_Shin"),TEXT("R_Foot")});
        if (Grip[0]+Grip[1]+Brace[0]+Brace[1]+GroundIK[0]+GroundIK[1] < .01f) return true;
        Root.AddToTranslation(FVector(0,0,HipDrop*(1-Reach)));

        // 先算躯干前倾和根骨偏移，再在模型空间求解 IK。
        auto Index = [&](FName Name) {
            return Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Name)));
        };
        FTransform Chest = Pose[Index(TEXT("Spine"))] * Pose[Index(TEXT("Hips"))] * Root;
        const FVector ToLip = (Palm[0]*Grip[0]+Palm[1]*Grip[1])/FMath::Max(.001f,Grip[0]+Grip[1]) -
            Chest.TransformPosition(FVector(0,-5,26));
        const float Support = FMath::Max(Grip[0],Grip[1]) * (1-FMath::SmoothStep(96.f,143.f,float(ToLip.Size())));
        const FVector Lean = (ToLip-ToLip.GetClampedToMaxSize(34)).GetClampedToMaxSize(64)*Support;
        Root.AddToTranslation(Lean);
        Chest.AddToTranslation(Lean);
        const FTransform Pelvis = Pose[Index(TEXT("Hips"))]*Root;
        for (int i=0; i<2; ++i)
        {
            const bool bFootOnWall = Brace[i]>.01f && !AcrossWall.IsNearlyZero();
            if (!bFootOnWall && GroundIK[i]<.01f) continue;
            auto& Thigh = Pose[Index(i ? TEXT("R_Thigh") : TEXT("L_Thigh"))];
            auto& Shin = Pose[Index(i ? TEXT("R_Shin") : TEXT("L_Shin"))];
            auto& Foot = Pose[Index(i ? TEXT("R_Foot") : TEXT("L_Foot"))];
            FTransform Hip = Thigh*Pelvis, Knee = Shin*Hip, End = Foot*Knee;
            const FVector Pole = Hip.GetLocation()+(bFootOnWall ? FVector(i ? -54 : 54,12,8) : FVector(i ? -8 : 8,65,0));
            FVector Goal = Ankle[i];
            float Weight = Brace[i];
            FQuat Rotation;
            if (bFootOnWall)
                Rotation = FQuat::FindBetweenNormals(FVector::RightVector,AcrossWall.GetSafeNormal())
                    * FQuat(FVector::ForwardVector,FMath::DegreesToRadians(18.f))*Basis;
            else
            {
                Goal = End.GetLocation();
                // 摆动腿保留动画里的抬脚高度，抵消骨盆下沉的影响。
                const float Lift = FMath::Max(0.f,float(Goal.Z)-HipDrop+1.7f);
                Goal.Z = FloorZ[i]+Lift;
                Weight = GroundIK[i]*(1-Reach);
                Rotation = FQuat::FindBetweenNormals(FVector::UpVector,FloorUp[i])*Basis;
                Rotation = FQuat::Slerp(Rotation,End.GetRotation(),FMath::SmoothStep(2.f,14.f,Lift));
            }
            AnimationCore::SolveTwoBoneIK(Hip,Knee,End,Pole,Goal,false,1.,1.);
            End.SetRotation(Rotation);
            Weight *= 1-FMath::SmoothStep(2.f,20.f,float(FVector::Dist(End.GetLocation(),Goal)));
            Thigh.BlendWith(Hip.GetRelativeTransform(Pelvis),Weight);
            Shin.BlendWith(Knee.GetRelativeTransform(Hip),Weight);
            Foot.BlendWith(End.GetRelativeTransform(Knee),Weight);
        }
        for (int i=0; i<2; ++i)
        {
            if (Grip[i]<.01f) continue;
            auto& A = Pose[Index(i ? TEXT("R_Upper") : TEXT("L_Upper"))];
            auto& B = Pose[Index(i ? TEXT("R_Lower") : TEXT("L_Lower"))];
            auto& C = Pose[Index(i ? TEXT("R_Hand") : TEXT("L_Hand"))];
            FTransform Shoulder = A*Chest, ElbowPose = B*Shoulder, Wrist = C*ElbowPose;
            const FVector Pole = Shoulder.GetLocation()+FVector(i ? -38 : 38,-32,-28);
            AnimationCore::SolveTwoBoneIK(Shoulder,ElbowPose,Wrist,Pole,Palm[i],false,1.,1.);
            Wrist.SetRotation(FRotationMatrix::MakeFromZY(PalmUp[i],AcrossWall).ToQuat()*Basis);
            const float Weight = Grip[i]*(1-FMath::SmoothStep(2.f,21.f,float(FVector::Dist(Wrist.GetLocation(),Palm[i]))));
            A.BlendWith(Shoulder.GetRelativeTransform(Chest),Weight);
            B.BlendWith(ElbowPose.GetRelativeTransform(Shoulder),Weight);
            C.BlendWith(Wrist.GetRelativeTransform(ElbowPose),Weight);
        }
        return true;
    }
};

FAnimInstanceProxy* UArenaPlayerAnim::CreateAnimInstanceProxy() { return new FPlayerPoseProxy(this); }
void UArenaPlayerAnim::DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) { delete static_cast<FPlayerPoseProxy*>(Proxy); }
