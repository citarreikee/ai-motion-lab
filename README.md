# Motion Lab · 粒子动效与 ESP32 圆屏

在浏览器预览 14 款粒子动效和 4 款 Bloub 预设，或者把它们装进微雪 ESP32-S3-Touch-AMOLED-1.75C。设备版另含玻璃光环，共 19 款，支持左右滑动和短按电源键熄屏、亮屏。

**[下载 19 款 C++ 合集](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-all.zip)**　·　[按动效下载单款工程](device/README.md#按动效下载)　·　[设备配置与烧录](device/README.md#在同款板上运行)　·　[从 Canvas 和 WebGL 到 ESP32 的方法与公式](device/PORTING.md)

![设备端 C++ 生成的粒子和 Bloub 预览](device/gallery.png)

## 从单款开始

例如要复现 **41 白色花序**，先[下载 41 号源码](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-41.zip)，解压后用 Arduino IDE 打开 `GlassMotion/GlassMotion.ino`。单款包带齐驱动和资源，开机直接播放选中动效。要改动旋转速度、波长和粒子大小，见 [Scenes.h](device/GlassMotion/Scenes.h#L50)。

目标板使用 32 MB Flash、OPI PSRAM 和 466 × 466 的 CO5300 屏幕。上传会改写设备的引导程序、分区表和应用，请先核对板型并备份原有数据。公开工程采用标准 Arduino 分区。

## 在浏览器预览

在仓库根目录运行以下命令，无需 npm 或模型 API。

```sh
python3 -m http.server 8000 --bind 127.0.0.1
```

打开 [本机首页](http://127.0.0.1:8000/)，支持搜索、收藏、对比、对话内嵌预览、时间轴和明暗主题。选择动效后，预览台下方提供对应的 C++ 下载与实现链接。可通过 [41 号直达链接](http://127.0.0.1:8000/?scene=41) 或 [毛绒预设](http://127.0.0.1:8000/bloub.html?preset=plush) 打开指定效果。

- [粒子库](index.html) 收录 01–13 和黑底白色版 41，编号与设备端一致。
- [Bloub 原版实验室](bloub.html) 保留 14 种形状、4 种材质、6 种持续状态和 10 种动作。设备端提供首页四款固定预设。浏览器高级材质需要 WebGL 2，缺少支持时平面模式用 Canvas 2D，其他材质显示原版静态预览。
- [产品动效研究](product-studies.html) 是独立研究页。闭源产品案例为独立视觉近似，不代表官方实现或真实推理过程。

## 来源与署名

Bloub 由 **Jérémy Perret / MeowSora** 创作，遵循 MIT 许可。浏览器使用[上游原版核心](https://github.com/meowsora/bloub/tree/5e8392623d2da16504d67ba6eeb36038963510d0/packages/core/src)，仅移除 TypeScript 类型。ESP32 使用原版采样器生成的姿态与预计算材质，实时合成轮廓和眼睛，复杂光照与 WebGL 存在差异。

[上游仓库](https://github.com/meowsora/bloub) · [MIT 许可](vendor/bloub/LICENSE.txt) · [固定版本](vendor/bloub/UPSTREAM.txt) · [Inter 字体许可](device/tools/Inter-OFL.txt) · [玻璃光环参考](https://x.com/localghost/status/2137408538947580364)
