# 12864 OLED（SSD1306）软件 SPI 接入记录

> 适用板子：QX-MINI51（STC89C52RC，8K Flash）
> 状态：2026-11-30 **已烧录验证通过**（STC89C52RC 11.0592M，静态文字显示正常、无雪花）。
> 固件 7171/8192 字节，最终代码见 `main.c`。

## 1. 接线

屏幕为 0.96" 4 线 SPI 的 SSD1306 模块（7Pin：GND/VCC/D0/D1/RES/DC/CS）:

| OLED 引脚 | 功能 | 单片机引脚 | 说明 |
|---|---|---|---|
| VCC | 电源 | VCC | 屏多为 3.3~5V 宽压；板子 5V 直供一般可以 |
| GND | 地 | GND | |
| D0 | SCK 时钟 | **P0.7** | |
| D1 | MOSI 数据 | **P0.6** | |
| RES | 复位 | **P0.5** | 部分模块 RES 已接 RC 复位，可悬空 |
| DC | 命令/数据 | **P2.0** | |
| CS | 片选 | **P2.1** | 单屏使用也可直接接地，但软件仍会驱动它 |

改接线只需改 `main.c` 顶部五个宏：`OLED_PIN_SCK / OLED_PIN_MOSI / OLED_PIN_RES / OLED_PIN_DC / OLED_PIN_CS`。

## 2. 代码结构

- `main.c`：唯一需要改的文件。初始化三行 + `oled_str()` 逐字显示。
- `device/oled.c/.h`：奈特的 SSD1306 驱动。为塞进 8K ROM 做了裁剪（见下）。
- `ECBM_LIB/`：只保留 gpio / soft_spi / ecbm_core(delay) 三条链路，uart/timer/eeprom/iic/spi 全部 `_EN=0`。

### 初始化代码（main.c）

```c
oled_set_soft_spi(&oled,D07,D06,D20,D05,D21);  // SCK,MOSI,DC,RES,CS
oled_init       (&oled,128,64,0,0,4);          // 128x64, 无偏移, 显示模式4
oled_clear_all  ();                            // 逐页显式清屏(关键,见第7节)
oled_show_demo  ();                            // 静态文字
```

`oled_clear_all()` 每页 `set_pos + 128字节` 显式清零，**不依赖** `oled_fill` 的水平
寻址自动跨页（详见第 7 节雪花根因）。

### CS 注意事项（重要）

库里的单字节写函数 `oled_write/oled_char/oled_set_pos` **不操作 CS**，CS 控制只存在于
`oled_init/oled_fill/oled_windows` 里。自己逐字/逐字节写之前必须成对拉低/拉高 CS：

```c
gpio_out(OLED_PIN_CS,0);
oled_str(&oled,0,0,"HELLO");
gpio_out(OLED_PIN_CS,1);
```

## 3. 为 8K ROM 做的裁剪（device/oled.h）

| 开关 | 值 | 效果 |
|---|---|---|
| `OLED_DISPLAY_MODE_EN` | 0 | 关掉显示模式测试函数与字模（~3.5KB） |
| `OLED_PRINTF_EN` | 0 | 关掉 oled_printf，避开 vsprintf/float 链（~2KB） |
| `OLED_AUTO_INIT_EN` | 0 | 关掉字符串解析初始化，避开 ECBM_STRING_EN 依赖（~2.4KB） |
| `OLED_WINDOWS_EN` | 0 | 关掉显存窗口/缓冲显示（~1.4KB） |
| `OLED_SOFT_SPI_EN` | 1 | 软件 SPI（本项目唯一启用的协议） |
| `OLED_SOFT_IIC_EN` | 0 | 不用 IIC |

`oled_char` 声明被移出 printf 折叠块（它和 printf 无依赖，是裸屏显示的基础 API）。

## 4. STC89C52RC 适配（ECBM_LIB）

原工程按 STC8H 配置（`ECBM_MCU=0x4805C4`），SFR 映射含 P0M0/P2M1 等 89C52 上不存在的寄存器。
两种方案：

1. **本项目采用的方案**：`ECBM_MCU_89C52=1` + `ECBM_GPIO_MODE_EN=0`，
   `gpio_mode()` 变成空操作（89C52 准双向口默认可推挽），
   `system_init()` 里的 `EX_SFR_ENABLE` 跳过。SDCC 编译、8051 汇编与 SFR 全部兼容。
2. 若日后需要完整 STC8 功能，换 STC8 板子并把 `ECBM_MCU_89C52` 改 0。

> 延时效准度依赖 `ECBM_SYSCLK_SETTING`（`ecbm_core.h`，默认 11.0592M）。
> 若板子晶振不是 11.0592M，OLED 依然能工作（软 SPI 无时序要求），但 `delay_ms` 会不准。

## 5. 构建

Linux（apt sdcc 4.5.0 + sdld）：

```sh
apt install sdcc            # 提供 sdcc/sdld，库在 /usr/share/sdcc/lib/small-stack-auto
make COMPILER_DIR=/usr      # 自动走 Makefile 里的 Linux 回退分支（无 i51-elf-ld 时）
```

产物：`build/ECBMV3/ecbm.hex`（Intel HEX）。

Windows / EIDE 用户：`COMPILER_DIR` 指向 EIDE 自带 sdcc 时走原 elf+objcopy 路径，本仓库的
Makefile 已按 `wildcard $(COMPILER_DIR)/bin/i51-elf-ld` 自动探测，两条路都通。

## 6. 烧录

STC89C52RC 走串口 ISP（板上 ISP1 排针/或 USB-TTL 模块的 TX/RX 与 MCU P3.0/P3.1 交叉相连）:

```sh
# 断电状态下按住板载按键再上电（或直接给 ISP1 冷启动），让芯片进入 ISP
stcgal -p /dev/ttyUSB0 ./build/ECBMV3/ecbm.hex
```

或用 STC-ISP 图形工具，选对型号 STC89C52RC、串口号，点击“下载”后给单片机上电。

> 宿主机当时没有 /dev/ttyUSB* 或 /dev/ttyACM*：插上 USB 串口线后先
> `ls /dev/tty*` 看一眼；没有就查线（很多线只供电不传数据）。

## 7. 上机排查顺序（屏幕不亮时）

1. **确认供电**：量屏的 VCC/GND 间是否有 3.3~5V。有些模块 3.3V 专用，接 5V 会不亮甚至烫。
2. **量复位波形**：上电瞬间 RES 应有先低后高的跳变（程序里有 100ms 低电平）。
3. **看初始化是否执行**：库在 `oled_init` 里连发约 20 条命令，任一环节断了就是黑屏。
4. **显示模式不对（左右镜像/上下颠倒/花屏）**：改 `oled_init(...,4)` 最后那个参数，
   试 0~15；`4` 是大多数常见模块的正常值。这是 SSD1306 与面板 COM/SEG
   扫描方向相关，硬件差异无法用软件规避。
5. **CS 没有成对拉低/拉高**：单字节写不进屏，是排查时最高频的坑（见第 2 节）。
6. **D0/D1 接反**：D0 必须是 SCK、D1 必须是 MOSI。接反的表现是屏幕完全没有反应。
7. **DC 接错**：DC 悬空/接错时命令会当数据写，表现为黑屏或全屏杂乱点。

## 8. 后续可选

- 需要中文/自定义字模：关掉 `OLED_PRINTF_EN` 后仍可用 `oled_char` 逐字送
  6x8 点阵（`F6x8` 数组在 oled.c 中无条件保留，替换成自己的字模表即可）。
- 需要整屏缓冲动画：把 `OLED_WINDOWS_EN` 打开，用 `oled_set_buf/oled_windows`。
  8K ROM 下需同时评估空间（当前余量 ~1.1KB，开窗口机制约需 1.4KB，会超，
  要先关掉别的东西或换 16K+ 的芯片）。

## 9. 排障教训：OLED 照片不可信（2026-11-30）

手机相机拍 SSD1306 屏幕会出现**卷帘快门伪影**：SSD1306 按 COM 行逐行驱动，
相机逐行曝光与之形成差拍，照片上会叠加一条平滑移动的明暗波纹，
**足以把屏幕真实内容（如黑白标尺条纹）完全盖住**。本次排障中，
 shot2.png（页标尺）的分析因此得出完全错误的结论，浪费了多轮尝试。

规则：
- **排障 OLED 显示问题，以人眼直接看的为准**，不要让用户拍照分析像素；
- 确实需要留证时，让用户拍**视频**再抽帧，或换全局快门相机；
- 软件侧的定位手段优先用"页标尺/字符编号"这类**人眼可读**的图案，
  不要依赖事后图像分析。