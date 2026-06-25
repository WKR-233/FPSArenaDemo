# Repository Cleanup Guide

本项目提交 GitHub 时建议只保留源码、配置、地图资源和说明文件。UE 生成目录和打包产物体积很大，应该通过 `.gitignore` 排除。

## 应提交

- `Config/`
- `Content/`
- `Source/`
- `Tools/`
- `Docs/`
- `FPSArenaDemo.uproject`
- `README.md`
- `.gitignore`
- `SetupProject.cmd`
- `BuildFromAsciiPath.cmd`

## 不应提交

- `Binaries/`
- `Intermediate/`
- `Saved/`
- `DerivedDataCache/`
- `.localappdata/`
- `Android_ASTC/`
- `Build/Android/`
- `Build/Android_ASTC/`
- `*.apk`
- `*.obb`
- `*.aab`
- 嵌套复制出来的 `/FPSArenaDemo/`

## 当前本地大目录

这些目录可以在确认不需要保留本地构建缓存后删除。UE 会在下次编译、打开编辑器或打包时重新生成。

- `Intermediate/`
- `Binaries/`
- `Saved/`
- `DerivedDataCache/`
- `Android_ASTC/`
- `.localappdata/`

`Android_ASTC/` 中的 APK 如果是最终提交版本，建议复制到 GitHub Release 或网盘后再清理本地目录。

## Git 初始化建议

当前如果 `git status` 提示 `not a git repository`，需要重新初始化仓库：

```powershell
Set-Location D:\FPSArenaDemo
git init
git add Config Content Source Tools Docs FPSArenaDemo.uproject README.md .gitignore SetupProject.cmd BuildFromAsciiPath.cmd
git status
```

确认暂存内容没有包含缓存目录或 APK 后，再提交：

```powershell
git commit -m "Complete FPS arena demo"
```
