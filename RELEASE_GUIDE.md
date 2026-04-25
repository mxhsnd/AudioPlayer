# AudioPlayer Release 打包指南

## 项目依赖分析

### Qt 模块
- **Qt6::Widgets** - GUI 组件
- **Qt6::Multimedia** - 音频播放 (内部使用 FFmpeg 插件)
- **Qt6::Svg** - SVG 图标支持
- **Qt6::LinguistTools** - 国际化工具

### FFmpeg 依赖
**重要**: 本项目使用 `Qt6::Multimedia` 模块，该模块在 Qt 6.x 中**内置依赖 FFmpeg**。
- Qt 6.8.3 的 Multimedia 模块使用 `QFFmpegMediaPlugin` 作为后端
- **无需单独安装 FFmpeg**，Qt 的 `windeployqt` 工具会自动复制所需的 FFmpeg DLL

### 支持的音频格式
**无损格式（Lossless）:**
- FLAC (.flac) - Free Lossless Audio Codec
- WAV (.wav) - 无压缩 PCM
- AIFF (.aiff, .aif) - Apple 无损
- APE (.ape) - Monkey's Audio
- WavPack (.wv)
- ALAC (.alac) - Apple Lossless

**有损格式（Lossy）:**
- MP3 (.mp3)
- OGG Vorbis (.ogg)
- AAC (.aac, .m4a)
- WMA (.wma)
- Opus (.opus)

---

## Release 打包步骤

### 1. 编译 Release 版本

在 Qt Creator 中：
1. 选择 **Release** 构建配置（左下角构建套件旁边）
2. 点击 **构建** → **重新构建项目**

或使用命令行：
```powershell
cd C:\Users\mayin\Desktop\MoleTools\AudioPlayer
mkdir build-release
cd build-release
cmake -S .. -B . -DCMAKE_BUILD_TYPE=Release -G "MinGW Makefiles"
cmake --build . --config Release
```

### 2. 找到生成的 .exe 文件

Release 构建完成后，`AudioPlayer.exe` 位于：
```
build\Desktop_Qt_6_8_3_MinGW_64_bit-Release\AudioPlayer.exe
```

### 3. 创建发布目录

```powershell
# 创建发布文件夹
mkdir C:\Users\mayin\Desktop\AudioPlayer_Release

# 复制 exe 到发布文件夹
copy "build\Desktop_Qt_6_8_3_MinGW_64_bit-Release\AudioPlayer.exe" "C:\Users\mayin\Desktop\AudioPlayer_Release\"
```

### 4. 使用 windeployqt 自动部署依赖

**核心步骤** - 这会自动复制所有必要的 Qt DLL、插件（包括 FFmpeg）：

```powershell
# 添加 Qt 到 PATH（如果尚未添加）
$env:PATH = "C:\Qt\6.8.3\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;" + $env:PATH

# 运行 windeployqt
cd C:\Users\mayin\Desktop\AudioPlayer_Release
windeployqt --release --no-translations AudioPlayer.exe
```

**windeployqt 会自动处理：**
- Qt6Core.dll, Qt6Gui.dll, Qt6Widgets.dll
- Qt6Multimedia.dll, Qt6Network.dll
- Qt6Svg.dll
- **FFmpeg DLLs** (avcodec, avformat, avutil, swresample, swscale 等)
- 平台插件 (platforms/qwindows.dll)
- 多媒体插件 (multimedia/ffmpegmediaplugin.dll)
- 图像格式插件 (imageformats/)
- 样式插件 (styles/)

### 5. 复制自定义资源（可选）

如果你有自定义图标：
```powershell
# 复制应用图标（如果有）
copy "app_icon.png" "C:\Users\mayin\Desktop\AudioPlayer_Release\"
# 或 SVG 版本
copy "app_icon.svg" "C:\Users\mayin\Desktop\AudioPlayer_Release\"
```

### 6. 验证部署

**发布文件夹结构应类似于：**
```
AudioPlayer_Release/
├── AudioPlayer.exe
├── Qt6Core.dll
├── Qt6Gui.dll
├── Qt6Widgets.dll
├── Qt6Multimedia.dll
├── Qt6Network.dll
├── Qt6Svg.dll
├── avcodec-61.dll        ← FFmpeg
├── avformat-61.dll       ← FFmpeg
├── avutil-59.dll         ← FFmpeg
├── swresample-5.dll      ← FFmpeg
├── swscale-8.dll         ← FFmpeg
├── libgcc_s_seh-1.dll
├── libstdc++-6.dll
├── libwinpthread-1.dll
├── platforms/
│   └── qwindows.dll
├── multimedia/
│   └── ffmpegmediaplugin.dll
├── imageformats/
│   ├── qsvg.dll
│   ├── qico.dll
│   └── ...
├── iconengines/
│   └── qsvgicon.dll
├── styles/
│   └── qmodernwindowsstyle.dll
└── app_icon.png (可选)
```

### 7. 测试

在**另一台没有安装 Qt 的电脑**上测试：
1. 复制整个 `AudioPlayer_Release` 文件夹
2. 双击 `AudioPlayer.exe`
3. 测试：
   - 添加音频文件
   - 播放/暂停/停止
   - 渐弱停止功能
   - 保存/加载项目

---

## 常见问题

### Q: 启动时报 "找不到 xxx.dll"
**A:** 再次运行 `windeployqt`，确保使用正确的 Qt 版本路径。

### Q: 音频无法播放
**A:** 确保 `multimedia` 文件夹和 FFmpeg DLL 都存在。

### Q: 图标不显示
**A:** 确保 `iconengines/qsvgicon.dll` 和 `imageformats/qsvg.dll` 存在。

---

## 打包为单个安装包（可选）

推荐使用 [Inno Setup](https://jrsoftware.org/isinfo.php) 或 [NSIS](https://nsis.sourceforge.io/) 创建安装程序。

---

## 清单检查

- [ ] Release 模式编译成功
- [ ] 运行 windeployqt
- [ ] 验证 FFmpeg DLL 存在
- [ ] 验证多媒体插件存在
- [ ] 在无 Qt 环境的电脑上测试通过
- [ ] 复制自定义图标（如有）
