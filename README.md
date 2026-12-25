<div align="center">
  <h1>Cat Cursor · 暹罗皮肤</h1>
  <p>给那只追着鼠标跑的小黑猫，换一身暹罗色。</p>
  <img src="docs/siamese.png" width="352" alt="暹罗皮肤的设置预览，奶油色身体、深咖色脸耳爪尾、冰蓝色细眼圈">
  <p><a href="https://github.com/jooollyzhao/CatCursor-Siamese/releases/latest"><strong>下载暹罗皮肤</strong></a>　·　<a href="https://cat-cursor-xi.vercel.app/#play">玩网页原作</a>　·　<a href="https://github.com/0xlau/CatCursor/releases/tag/v1.0.2">获取 Mac 原版</a></p>
</div>

**我们只做了暹罗皮肤和接入皮肤需要的小改动。** 猫的造型、步态、伸爪、摇尾巴和睡觉的动作都来自原作。

- **猫咪设计、动作和动画引擎**来自 [@bitan_builds](https://x.com/bitan_builds) 的 [Cat cursor 网页原作](https://cat-cursor-xi.vercel.app/#play)。
- **macOS 桌面客户端**基于 [0xlau/CatCursor v1.0.2](https://github.com/0xlau/CatCursor/tree/v1.0.2)。鼠标跟随、拖拽、点击穿透和菜单栏交互沿用这个项目的实现。
- **这个仓库**给小猫换上奶油色身体、深咖色脸耳爪尾和冰蓝色细眼圈。在设置里可以切回黑猫。

## 在 Mac 上使用

适用于 Apple 芯片的 Mac，需 macOS 14 或更新系统。

1. 从 [0xlau 的 v1.0.2 发布页](https://github.com/0xlau/CatCursor/releases/tag/v1.0.2) 下载原版，把 `Cat Cursor.app` 放到「应用程序」。如果它已经在运行，先从菜单栏猫头退出。
2. 下载[暹罗皮肤 ZIP](https://github.com/jooollyzhao/CatCursor-Siamese/releases/latest/download/CatCursor-Siamese-macOS-arm64.zip)，解压后打开 `Cat Cursor Siamese.app`。两个应用也可以放在同一文件夹，保留原版文件名即可。
3. 点菜单栏猫头 → 设置，可以切换配色、调整大小、跟随速度、光标间距和箭头显示。小猫不会发出声音。

**请保留原版应用。** 皮肤启动时只读加载原版的动画资源，校验通过才运行。无需同时启动两个应用。删除皮肤后仍可单独打开原版。

下载包采用本地临时签名，未经过 Apple 公证。若 macOS 拦截，可按下文从源码在本机编译。

## 从源码构建

使用 Apple 芯片的 Mac 和 Swift 6.2 或更新的命令行工具。构建本身不需要原版，运行或测试需要。

```sh
git clone https://github.com/jooollyzhao/CatCursor-Siamese.git
cd CatCursor-Siamese
skin="$(bash build-skin.sh)"
open "$skin"
```

运行 `bash test.sh "/Applications/Cat Cursor.app"`，可以离屏检查配色、比较黑猫和暹罗的透明度，并在 `build/preview.png` 查看结果。

## 配色怎么跟着猫动

[Tint.js](Tint.js) 读取原引擎算出的关节位置，把耳尖、四爪和尾巴的颜色画在对应位置。转头时，深色面罩也跟着转。[Color.js](Color.js) 在绘制时应用这层毛色和眼圈颜色。动作由原来的播放器决定。

具体文件来源和改动见[来源说明](CREDITS.md)。这是独立维护的非官方皮肤。

---

**English** · An independent Siamese coat for [0xlau’s macOS Cat Cursor](https://github.com/0xlau/CatCursor/tree/v1.0.2). Cat design, motion and engine by [@bitan_builds](https://cat-cursor-xi.vercel.app/#play). This project adds the coat and its integration. Keep the original v1.0.2 app in Applications, quit it, then open the skin. The release requires Apple silicon and macOS 14 or later. It is ad hoc signed and not notarized.
