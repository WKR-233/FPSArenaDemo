"""Full-editor PIE regression. Run once with one standalone player and once with a two-player listen server."""
import time
import traceback
from pathlib import Path
import unreal as ue

game = ue.GameplayStatics
editor = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
V = ue.Vector
root = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
output = root / "Docs/Screenshots/UI"
output.mkdir(parents=True, exist_ok=True)
two_players = "-ArenaUITwoPlayers" in ue.SystemLibrary.get_command_line()

def command(world, text):
    ue.SystemLibrary.execute_console_command(world, text, game.get_player_controller(world, 0))

def probe(world, action):
    command(world, "Arena.UI.Verify " + action)

def actors(world, cls):
    return game.get_all_actors_of_class(world, cls)

def run():
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    ue.SystemLibrary.execute_console_command(world, "Arena.UI.Play")
    deadline = time.monotonic() + 35
    while True:
        worlds = ue.EditorLevelLibrary.get_pie_worlds(False)
        if len(worlds) == (2 if two_players else 1) and all(game.get_player_pawn(w, 0) for w in worlds):
            break
        assert time.monotonic() < deadline, "PIE players failed to connect"
        yield .1
    yield 1.2
    host = next(w for w in worlds if game.get_game_mode(w))
    client = next((w for w in worlds if w != host), host)
    pc = game.get_player_controller(host, 0)
    player = game.get_player_pawn(host, 0)
    states = [game.get_game_state(w) for w in worlds]
    assert all(not s.is_match_started() for s in states)
    probe(host, "snapshot")
    probe(host, "capture 01_MainMenu")
    yield .35
    probe(host, "click Address")
    yield .3
    probe(host, "type 127.0.0.1")
    yield .25
    assert pc.get_hud().is_editing_address()
    assert pc.get_hud().get_join_address() == "127.0.0.1"
    probe(host, "type 2")
    yield .15
    assert pc.get_hud().get_join_address() == "127.0.0.12"
    for key in ("One", "Two", "Three", "Four", "M"):
        command(host, "Input.+key "+key+" true")
        yield .04
        command(host, "Input.-key "+key)
    probe(host, "snapshot")
    yield .25
    assert all(not s.is_match_started() for s in states), "IP entry activated a shortcut"
    probe(host, "click START GAME")
    yield 1.8
    assert all(s.is_match_started() and s.get_wave_number()==1 for s in states), "start button or replication"
    bots = actors(host, ue.EnemyCharacter)
    assert len(bots)==3
    target = bots[0]
    for bot in bots:
        bot.character_movement.disable_movement()
    for bot, y in zip(bots[1:], (-1260, 1270)):
        bot.set_actor_location(V(150, y, 98), False, True)
    player.set_actor_location(V(-2050, 0, 96), False, True)
    target.set_actor_location_and_rotation(V(-1470,35,98), ue.Rotator(yaw=180), False, True)
    if two_players:
        ally = next(a for a in actors(host,ue.FPSArenaCharacter) if a != player)
        ally.set_actor_location(V(-1680,-190,96),False,True)
        game.apply_damage(ally,15,None,target,None)
    yield .5
    pc.set_control_rotation(ue.MathLibrary.find_look_at_rotation(pc.player_camera_manager.get_camera_location(),target.get_actor_location()+V(0,0,20)))
    yield .25
    command(host, "Input.+key LeftMouseButton true")
    while target.get_health()==70:
        yield .01
    command(host, "Input.-key LeftMouseButton")
    assert target.get_health()==35
    game.apply_damage(player,70,None,target,None)
    yield .075
    probe(host,"capture 02_CombatHUD")
    probe(host,"snapshot")
    yield .55
    assert player.get_health()==30
    if two_players:
        assert game.get_player_pawn(client,0).get_health()==85
        probe(client,"snapshot")
    command(host, "Input.+key LeftMouseButton true")
    while states[0].get_team_kills()==0:
        yield .01
    command(host, "Input.-key LeftMouseButton")
    yield .23
    assert all(s.get_team_kills()==1 for s in states)
    probe(host,"snapshot")
    probe(host,"click PAUSE")
    yield .4
    probe(host,"snapshot")
    if not two_players:
        assert game.is_game_paused(host), "pause button did not consume the click"
    probe(host,"capture 03_PauseMenu")
    yield .3
    probe(host,"click RESUME")
    yield .4
    assert not game.is_game_paused(host)
    # Advance the remaining waves with authoritative damage. Distribute credit to both real controllers.
    controllers=actors(host,ue.FPSArenaPlayerController)
    # Verify that a real death, its respawn timer and a nonzero death counter survive
    # the first round, and that the counter is cleared when the rematch is accepted.
    victim = controllers[-1]
    old_pawn = victim.get_controlled_pawn()
    game.apply_damage(old_pawn, 999, None, None, None)
    yield 3.6
    replacement = victim.get_controlled_pawn()
    assert replacement and replacement != old_pawn and replacement.get_health()==100
    assert sum(p.get_death_count() for p in actors(host,ue.FPSArenaPlayerState))==1
    deadline=time.monotonic()+55
    while not all(s.is_match_ended() for s in states):
        gs=game.get_game_state(host)
        for bot in actors(host,ue.EnemyCharacter):
            if bot.get_health()>0 and not gs.is_match_ended():
                killer=controllers[gs.get_team_kills()%len(controllers)]
                game.apply_damage(bot,999,killer,killer.get_controlled_pawn(),None)
        assert time.monotonic()<deadline, "victory timeout"
        yield .25
    yield .6
    assert all(s.get_wave_number()==6 and s.get_team_kills()==25 for s in states)
    for w in worlds: probe(w,"snapshot")
    probe(host,"capture 04_VictoryScreen")
    yield .4
    probe(client,"click PLAY AGAIN")
    yield 1.0
    for w,s in zip(worlds,states):
        assert not s.is_match_ended() and s.get_wave_number()==1 and s.get_team_kills()==0
        assert len(actors(w,ue.EnemyCharacter))==3
        players=actors(w,ue.FPSArenaCharacter)
        assert len(players)==len(worlds) and all(p.get_health()==100 for p in players)
        roster=actors(w,ue.FPSArenaPlayerState)
        assert len(roster)==len(worlds) and all(p.get_kill_count()==0 and p.get_death_count()==0 for p in roster)
        probe(w,"snapshot")
    assert set(worlds)==set(ue.EditorLevelLibrary.get_pie_worlds(False))
    yield .25
    ue.log("ARENA UI PASSED players="+str(len(worlds)))

def finish():
    ue.unregister_slate_post_tick_callback(handle)
    editor.editor_request_end_play()
    ue.EditorPythonScripting.set_keep_python_script_alive(False)

runner = run()
next_step = 0
timeout = time.monotonic()+110
def tick(dt):
    global next_step
    try:
        assert time.monotonic()<timeout, "UI test deadline"
        if time.monotonic()>=next_step:
            next_step=time.monotonic()+next(runner)
    except StopIteration:
        finish()
    except Exception:
        ue.log_error("ARENA UI FAILED "+traceback.format_exc())
        finish()

ue.EditorPythonScripting.set_keep_python_script_alive(True)
handle=ue.register_slate_post_tick_callback(tick)
