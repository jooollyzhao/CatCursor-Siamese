<div align="center">
  <h1>Cat Cursor · 暹罗皮肤</h1>
  <p>给那只追着鼠标跑的小黑猫，换一身暹罗色。今天想糊到哪一档？</p>
  <img src="docs/siamese-depths.png" width="760" alt="暹罗四档毛色从左到右为奶油、浅烘、深烘、焦糊。上排是白底站姿，下排是深色背景下的睡姿。">
  <p><a href="https://github.com/jooollyzhao/CatCursor-Siamese/releases/latest/download/CatCursor-Siamese-macOS-arm64.zip"><strong>下载 Mac 版 ↓</strong></a>　·　<a href="https://cat-cursor-xi.vercel.app/#play">玩网页原作</a>　·　<a href="https://github.com/0xlau/CatCursor/releases/tag/v1.0.2">上游 Mac 项目</a></p>
</div>

**只下载一个 ZIP，解压后打开 `Cat Cursor Siamese.app`。** 首次启动会自动准备所需文件，之后可离线使用。适用于 Apple 芯片 Mac，需 macOS 14 或更新系统。

## 调整暹罗糊度

点 **菜单栏猫头 → 设置 → 暹罗**，在预览下方的「暹罗糊度」里选 **奶油、浅烘、深烘、焦糊**。点一下就能看到变化。小猫会记住这一档，切到黑猫再切回来也一样。

**奶油**沿用旧版的原色，也是默认配色。如果常用白底网页或文档，可以试试**深烘**或**焦糊**。四档只改变毛色，冰蓝眼圈、造型和动作都一样。

## 在 Mac 上使用

[下载暹罗版](https://github.com/jooollyzhao/CatCursor-Siamese/releases/latest/download/CatCursor-Siamese-macOS-arm64.zip) · [查看版本和校验文件](https://github.com/jooollyzhao/CatCursor-Siamese/releases/latest)

如果你已经在用 Cat Cursor 或旧版皮肤，先点菜单栏猫头 → 退出。打开新版本后，小猫就会跟着鼠标走。点菜单栏猫头 → 设置，可以切换黑猫和暹罗、调整大小、跟随速度、间距和系统箭头。小猫不会发出声音。

下载包采用本地临时签名，未经过 Apple 公证。若 macOS 拦截，可按下文从源码在本机编译。

## 小猫从哪里来

**我们只做了暹罗皮肤和接入皮肤需要的小改动。** 猫的造型、步态、伸爪、摇尾巴和睡觉的动作都来自原作。

- **猫咪设计、动作和动画引擎**来自 [@bitan_builds](https://x.com/bitan_builds) 的 [Cat cursor 网页原作](https://cat-cursor-xi.vercel.app/#play)。
- **macOS 桌面客户端**基于 [0xlau/CatCursor v1.0.2](https://github.com/0xlau/CatCursor/tree/v1.0.2)。鼠标跟随、拖拽、点击穿透和菜单栏交互沿用这个项目的实现。
- **这个仓库**提供四档暹罗毛色、冰蓝色眼圈和配色切换功能。

## 第一次打开时会发生什么

程序先查找同目录、`/Applications` 和 `~/Applications` 中兼容的 `Cat Cursor.app` 以及已经校验过的本机缓存。找到就直接使用，无需联网。

首次缺少依赖时，程序会从 [0xlau 的 v1.0.2 正式发布页](https://github.com/0xlau/CatCursor/releases/tag/v1.0.2) 获取约 3 MB 的原版 ZIP，核对大小、SHA-256、开发者签名和六份资源。原版应用完整保存在下面的专用目录，皮肤只读取显示和动画资源，不启动原版程序，也不改动「应用程序」里的文件。

```text
~/Library/Application Support/io.github.jooollyzhao.CatCursorSiamese/Upstream/v1.0.2/
```

网络中断时可以重试或取消。若要完全离线安装，可以事先把兼容的原版放在「应用程序」或皮肤旁边。删除专用缓存后，在本机找不到兼容原版时会重新下载。

## 从源码构建

使用 Apple 芯片的 Mac 和 Swift 6.2 或更新的命令行工具。构建时无需预装 Cat Cursor。

```sh
git clone https://github.com/jooollyzhao/CatCursor-Siamese.git
cd CatCursor-Siamese
skin="$(bash build-skin.sh)"
open "$skin"
```

运行 `bash test.sh --download` 可在临时目录中验证首次下载、错误处理、离线启动和缓存修复。已有原版时，也可以运行 `bash test.sh "/Applications/Cat Cursor.app"` 做离线预览测试。测试会检查四档毛色、眼圈、轮廓和黑猫切换，并输出 `build/preview.png`。

## 配色怎么跟着猫动

[Tint.js](Tint.js) 读取原引擎算出的关节位置，把耳尖、四爪和尾巴的颜色画在对应位置。转头时，深色面罩也跟着转。[Color.js](Color.js) 在绘制时应用这层毛色和眼圈颜色。动作由原来的播放器决定。

具体文件来源和改动见[来源说明](CREDITS.md)。这是独立维护的非官方皮肤。

---

**English** · An independent Siamese coat for [0xlau’s macOS Cat Cursor](https://github.com/0xlau/CatCursor/tree/v1.0.2). Cat design, motion and engine by [@bitan_builds](https://cat-cursor-xi.vercel.app/#play). Choose one of four coat shades under the menu bar cat icon → Settings → 暹罗. The original cream shade is the default. The app remembers your choice. Download one ZIP, unzip it and open the skin. It reuses a compatible installation or fetches the verified upstream v1.0.2 release once (about 3 MB). Subsequent launches work offline. The release requires Apple silicon and macOS 14 or later. It is ad hoc signed and not notarized.
