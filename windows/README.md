# Cat Cursor 暹罗 · Windows x64 预览版

适用于 Windows 10 22H2 和 Windows 11 的 x64 电脑。解压整个 ZIP，打开 `CatCursor-Siamese.exe`，保留旁边的 `WebView2Loader.dll`。版本未签名，需安装 Microsoft Edge WebView2 Evergreen。详见[使用说明](使用说明.txt)。

## 第一次打开

公开包不包含原版动画脚本。程序先检查 `%LOCALAPPDATA%\CatCursorSiamese` 中的缓存，兼容第一版的五个脚本。也可以直接使用 EXE 同目录的 `Cat Cursor.app`、`Player` 文件夹或未解压的 [0xlau/CatCursor v1.0.2 原版 ZIP](https://github.com/0xlau/CatCursor/releases/tag/v1.0.2)。

缺少可用资源时，应用从 GitHub 下载同一份约 3 MB 的原包。Windows 与 Mac 共享 [PlayerStore.swift](../PlayerStore.swift) 里的地址、文件大小和 SHA-256，资源摘要来自 [Colors.swift](../Colors.swift)。程序只在内存中读取五份通过校验的脚本，不运行原包中的 Mac 可执行文件。完整原包校验通过后才写入 `Upstream\v1.0.2`，下次可离线使用。原包和角色的权利说明见[来源与改动](../CREDITS.md)。

## 构建

在 macOS 上安装 Python 3、MinGW-w64 和 curl，在 windows 目录中运行下列命令。

~~~sh
python3 build.py
~~~

默认输出在 `../build/windows`。构建脚本只下载固定版本的 Microsoft WebView2 SDK 和 [miniz 3.1.0](https://github.com/richgel999/miniz/tree/3.1.0)，校验后使用。也可以通过 `--sdk` 和 `--miniz` 指定本机的 NuGet 包和 miniz 源码 ZIP。构建无需原版动画。

## 显示和跟随

Win32 通过原始鼠标输入读取位置和手势。WebView2 通过共享内存传输画布，Windows 分层窗口透明且允许点击穿透。窗口关闭后小猫在托盘运行。保留系统箭头，默认静音。

按当前显示器刷新率调度帧，目标上限 144 Hz。上一帧返回后再安排下一帧。渲染落后时先移动已有图层。根据实际绘制位置缩小读回区域，遇到边缘像素或大范围特效时恢复读取全画布。宿主将直通 RGBA 转为预乘 BGRA 后交给 Windows 分层窗口。

## 验证

在 Mac 上用实际 v1.0.2 ZIP 验证首次加载、校验失败、离线重开、缓存修复和旧版兼容。测试在临时目录中运行，模拟下载结果。另可使用 Node.js、Playwright 和 Chromium 模拟 WebView2 消息，检查四档配色、动作和像素传输。

~~~sh
python3 build.py --test-release /path/to/CatCursor-macOS-universal.zip
mkdir -p ../build/test
for name in motion scheduler pixels; do
  c++ -std=c++17 -O2 "tests/$name.cpp" -o "../build/test/$name" && "../build/test/$name"
done
node tests/render.cjs "/path/to/Cat Cursor.app/Contents/Resources" ../build/test
~~~

仍需在 Windows 上复核首次联网、缓存命中、离线重开、托盘、跨屏缩放、拖动穿透和休眠唤醒。
