# Motion Lab · ESP32-S3 圆屏版

**[下载全部 19 款 C++ 源码](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-all.zip)**　·　[按动效下载](#按动效下载)　·　[移植方法与公式](PORTING.md)　·　[校验文件](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/SHA256SUMS)

目标板为 **Waveshare ESP32-S3-Touch-AMOLED-1.75C**，配备 466 × 466 的 CO5300、32 MB Flash 和 8 MB OPI PSRAM。设备离线运行，不需要网络、麦克风、SD 卡或第三方显示库。开机约三秒显示蓝云，右滑一次是白色花序，左滑一次是橙色毛绒。短按右上电源键暂停并熄屏，再短按从原位置继续。熄屏期间仍轮询按键。

![由设备端 C++ 渲染的 14 款粒子与 4 款 Bloub，编号仅用于查阅](gallery.png)

## 按动效下载

每行的 ZIP 均含完整 Arduino 工程、硬件驱动、共用渲染器和预计算资源。**单款包已设为固定播放该款**，左右滑动不会切换。要切换动效，请用合集或在 [Config.h](GlassMotion/Config.h) 中将 `singleScene` 改成 `false`。单款包和合集共用代码与资源，固件体积相近。

编号沿用初版设备目录。点击源码可定位到具体数学分支，02–12 共用[投影和着色](GlassMotion/Lab.h#L169)，88–91 共用[姿态采样](GlassMotion/Bloub.h#L3)。表中时间是动画或统计窗口长度，持续自转的相位跨窗口延续。

| 编号 | 动效 | 秒 | 核心实现 | 源码包 |
|---:|---|---:|---|---|
| 00 | 玻璃光环 | 23.146 | [光学截面与双层色散](GlassMotion/Motion.h#L110) | [下载 00](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-00.zip) |
| 01 | 星尘聚合 | 6.4 | [270 点球壳与斜环](GlassMotion/Scenes.h#L19) | [下载 01](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-01.zip) |
| 02 | 潮汐 | 5.6 | [螺旋压力波](GlassMotion/Particle.h#L4) | [下载 02](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-02.zip) |
| 03 | 双生 | 6.8 | [奇偶分组与双球](GlassMotion/Particle.h#L18) | [下载 03](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-03.zip) |
| 04 | 深旋 | 7.2 | [球面到圆环面](GlassMotion/Particle.h#L32) | [下载 04](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-04.zip) |
| 05 | 折跃 | 6.6 | [双螺旋](GlassMotion/Particle.h#L44) | [下载 05](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-05.zip) |
| 06 | 凝核 | 5.8 | [带延迟的向心收缩](GlassMotion/Particle.h#L56) | [下载 06](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-06.zip) |
| 07 | 经纬 | 7.4 | [六层纬线](GlassMotion/Particle.h#L69) | [下载 07](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-07.zip) |
| 08 | 晶相 | 8 | [超椭球径向映射](GlassMotion/Particle.h#L84) | [下载 08](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-08.zip) |
| 09 | 星漩 | 7.6 | [三条旋臂](GlassMotion/Particle.h#L99) | [下载 09](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-09.zip) |
| 10 | 回响 | 6.2 | [双层球壳](GlassMotion/Particle.h#L114) | [下载 10](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-10.zip) |
| 11 | 翻面 | 7 | [等面积展开](GlassMotion/Particle.h#L130) | [下载 11](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-11.zip) |
| 12 | 扭结 | 8.4 | [二三环面结](GlassMotion/Particle.h#L142) | [下载 12](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-12.zip) |
| 13 | 星尘 · 有感 | 10.4 | [七通道状态控制](GlassMotion/Scenes.h#L33) | [下载 13](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-13.zip) |
| 41 | 白色花序 | 7.5 | [黄金角与径向亮度波](GlassMotion/Scenes.h#L50) | [下载 41](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-41.zip) |
| 88 | 蓝云 · 平面 | 7.6 | [蓝色轮廓与笑眼](GlassMotion/Bloub.h#L18) | [下载 88](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-88.zip) |
| 89 | 章鱼 · 毛绒 | 7.6 | [毛绒底图与眼部阴影](GlassMotion/Bloub.h#L61) | [下载 89](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-89.zip) |
| 90 | 幽灵 · 镭射 | 5.6 | [四张镭射材质混合](GlassMotion/Skin.h#L84) | [下载 90](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-90.zip) |
| 91 | 方圆 · 点阵 | 3.2 | [灯珠覆盖测试](GlassMotion/Bloub.h#L43) | [下载 91](https://github.com/citarreikee/ai-motion-lab/releases/download/esp32-v1.0.0/MotionLab-91.zip) |

## 在同款板上运行

**上传会写入引导程序、分区表及应用，可能覆盖原厂程序和数据。** 需要恢复原厂功能时请先按[微雪官方文档](https://docs.waveshare.net/ESP32-S3-Touch-AMOLED-1.75C/)备份，并准备可用的恢复镜像。本工程使用 Arduino 的标准 32 MB 分区。已有其他分区布局时请先核对兼容性。

1. 解压 ZIP，在 Arduino IDE 2 的开发板管理器安装 **esp32 by Espressif Systems 3.3.10**。若管理器中找不到它，按 [Espressif 安装指南](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html) 添加稳定版索引。
2. 打开 [GlassMotion/GlassMotion.ino](GlassMotion/GlassMotion.ino)，保留整个同名文件夹。选择 **ESP32S3 Dev Module**，按下表设置。
3. 先点验证。确认板型、备份和 USB 端口后再上传。初次上传或端口不出现时，按住 BOOT 连接 USB，再松开 BOOT。进入下载模式时黑屏正常。上传后若停留在下载模式，松开 BOOT 并正常重启。

| Arduino IDE 选项 | 值 |
|---|---|
| CPU Frequency | 240 MHz |
| Flash Size / Flash Mode | 32 MB / DIO 80 MHz |
| PSRAM | OPI PSRAM |
| Partition Scheme | 32M Flash (4.8MB APP/22MB FATFS) |
| USB Mode | Hardware CDC and JTAG |
| USB CDC On Boot | Enabled |

### 使用 Arduino CLI

在解压后的目录或仓库的 `device/` 目录执行。编译只需 Arduino CLI 和 ESP32 核心，已经安装核心时可直接执行最后一行。

```sh
INDEX=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$INDEX"
arduino-cli core install esp32:esp32@3.3.10 --additional-urls "$INDEX"
bash tools/build.sh
```

需要上传时，先用 `arduino-cli board list` 找到目标板，替换下方的端口名。Windows 用户也可以直接采用上面的 IDE 步骤。

```sh
PORT=/dev/ttyACM0
FQBN='esp32:esp32:esp32s3:FlashSize=32M,FlashMode=dio,PSRAM=opi,USBMode=hwcdc,CDCOnBoot=cdc,CPUFreq=240,PartitionScheme=app5M_fat24M_32MB'
arduino-cli upload --port "$PORT" --fqbn "$FQBN" --input-dir build/bin GlassMotion
```

### 切换与调试

- 合集左滑前进、右滑后退，顺序为 `88 → 89 → 90 → 91 → 00 → 01 … 13 → 41 → 88`。页面不显示名称。断电后回到设定的启动页。
- 修改 `Config.h` 中的 `startScene` 可以更改启动页。填十进制整数，例如 `8`，请勿写成 `08`。无效编号会在编译时触发错误。
- 串口 115200，发送 `i` 查询当前页、触屏、按键和计数，`?` 查询上一完整窗口的平均帧率和最长帧间隔。合集还支持发送两位编号、`+` 或 `-` 切页。`!` 切换显示开关，正常运行无定时输出。
- 只能看到玻璃光环时，请检查 OPI PSRAM 设置。内存分配失败会回退到 00。触屏或按键无响应时先看 `tp` 和 `pm` 是否为 1，并核查板型。
- 更换板型须重新适配 [CO5300 驱动](GlassMotion/GlassMotion.ino) 和 [输入驱动](GlassMotion/Inputs.h)。本板 QSPI 时钟 38、片选 12、数据 4/5/6/7、复位 1。I²C SDA 15、SCL 14，触控复位 2、中断 11。板级连接见[官方引脚定义](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C/blob/main/examples/arduino/libraries/board_config/pin_config.h)。

### 复现范围

19 款动效及手势、电源键已在目标板的开发版合集验证。公开版改用标准分区、增加开机选页和固定播放开关。公开源码包做编译和桌面渲染验证。Bloub 移植的是首页四款预设的动作和材质，浏览器实验室中的任意换形、指针跟随和梳理毛发未移植。设备上的镭射反光和毛绒动态与 WebGL 版本存在差异。

Bloub © 2026 Jérémy Perret 与 MeowSora，见 [MIT 许可](tools/Bloub-LICENSE.txt)和[上游版本](tools/Bloub-UPSTREAM.txt)。玻璃光环参考[原演示](https://x.com/localghost/status/2137408538947580364)，字形使用 [Inter](tools/Inter-OFL.txt)。第三方许可只适用于相应材料。
