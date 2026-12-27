# 来源与改动

[Cat cursor](https://cat-cursor-xi.vercel.app/#play) 的猫咪设计和动画引擎由 [@bitan_builds](https://x.com/bitan_builds) 创作。感谢 [0xlau](https://github.com/0xlau) 把这只猫带到 Mac 桌面。本项目为它加了四档暹罗配色和相应的接入代码，并提供独立的 Windows 桌面客户端。

Mac 客户端基于 [0xlau/CatCursor v1.0.2](https://github.com/0xlau/CatCursor/tree/3fce9a372faf1710adb437d3466d3161b50f4a3b)。以下链接均指向采用的版本。

| 本仓库文件 | 来源和改动 |
| --- | --- |
| [Input.swift](Input.swift) | 沿用 [Motion/Input.swift](https://github.com/0xlau/CatCursor/blob/v1.0.2/Sources/CatCursor/Motion/Input.swift) 的跟随、拖拽和音量变化检测。 |
| [App.swift](App.swift)、[Agent.swift](Agent.swift)、[Settings.swift](Settings.swift) | 改自 [App 目录](https://github.com/0xlau/CatCursor/tree/v1.0.2/Sources/CatCursor/App)。接入皮肤，保存用户选择的毛色档位，并同步到设置预览和桌面。橘猫选项改成暹罗，默认选择暹罗，显示系统箭头，初始最大跟随速度设为 2000。 |
| [Resources](Resources) 中的中英文界面文案 | 沿用 [Assets](https://github.com/0xlau/CatCursor/tree/v1.0.2/Assets) 的本地化字符串。 |
| [Tint.js](Tint.js)、[Color.js](Color.js) | 本项目新增的四档毛色和眼圈绘制逻辑。 |
| [Colors.swift](Colors.swift)、[ExternalPlayer.swift](ExternalPlayer.swift) | 本项目新增的配色加载、资源匹配和原版定位逻辑。 |
| [FirstLaunch.swift](FirstLaunch.swift)、[PlayerStore.swift](PlayerStore.swift) | 首次运行时按需下载和校验上游发布包，管理离线依赖。 |
| [四档配色对比](docs/siamese-depths.png)、[原色预览](docs/siamese.png) | 本机运行皮肤的静态预览。猫咪造型和姿态来自 @bitan_builds，配色来自本项目。 |

## Windows 客户端

[Windows 版](windows/)使用 Win32、WebView2 和同一套毛色逻辑，参考上游的跟随和拖拽交互。包内不含原版动画。与 Mac 版一样，缺少本地资源时直接从上游获取 v1.0.2 的完整 ZIP，核对包大小和 SHA-256。程序使用 [miniz 3.1.0](https://github.com/richgel999/miniz/tree/3.1.0) 在内存中读取四个动画脚本和上游的 `overlay.js`，逐一校验后载入。Windows 版自带设置页，不运行 Mac 应用。

Windows 包随附 [Microsoft.Web.WebView2 1.0.2903.40](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.2903.40) 中的 x64 加载器，以及 WebView2、miniz 和上游项目的许可与声明。见下载包中的 `licenses` 目录。

## 原作与许可

[MIT 许可与上游版权声明](LICENSE.txt)随项目保留。原作的角色设计和动画代码另有权利归属，详见 [0xlau 的第三方声明](https://github.com/0xlau/CatCursor/blob/v1.0.2/THIRD_PARTY_NOTICES.md)。本仓库也[原样保留了这份声明](THIRD_PARTY_NOTICES.md)，文中的相对路径指向上游仓库。

公开源码和皮肤压缩包均不附带原动画引擎、动作文件或原版应用。以下为 Mac 版的处理方式。

已有兼容版本时直接复用，否则由用户的 Mac 从 [0xlau 的 GitHub Release](https://github.com/0xlau/CatCursor/releases/tag/v1.0.2) 获取原包并在本地校验。两种方式都会核对四个[动画模块](https://github.com/0xlau/CatCursor/blob/v1.0.2/ThirdParty/CatCursor/SHA256SUMS)和两份显示文件的 SHA-256，再由 WebKit 载入。公开包使用独立的应用标识，保留原版文件和偏好设置。

`build-skin.sh` 生成公开皮肤包。`build.sh --local` 供已有本地定制包的开发者重新编译自己的副本，要求上级目录存在带有 `Coat.js` 的定制应用。该副本不用于公开发布。
