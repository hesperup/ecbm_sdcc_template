# ecbm_sdcc_template

STC89C52RC（QX-MINI51 板）+ SDCC 的 ECBM 库工程模板，**已接入 128x64 OLED（SSD1306）软件 SPI 并完成烧录验证**。

## 分支说明

| 分支 | 内容 |
|---|---|
| `main` | 原模板状态（fork 自 ECBM 库，仅保留本体） |
| `oled-12864-spi` | **当前分支**：12864 OLED 软件 SPI 接入，STC89C52RC 适配，已上机验证 |

```sh
git clone https://github.com/hesperup/ecbm_sdcc_template.git
cd ecbm_sdcc_template
git checkout oled-12864-spi
```

## 硬件与接线

- 主控：**STC89C52RC**（经典 8051，8K Flash，晶振 11.0592M）
- 板子：QX-MINI51（原理图 `QX-MINI51-4-0.pdf`）
- 屏幕：0.96" 128x64 OLED（SSD1306，4 线 SPI，3.3V~5V 宽压）

| OLED 引脚 | 功能 | 单片机引脚 |
|---|---|---|
| VCC / GND | 电源 / 地 | VCC / GND |
| D0 | SCK 时钟 | P0.7 |
| D1 | MOSI 数据 | P0.6 |
| RES | 复位 | P0.5 |
| DC | 命令/数据 | P2.0 |
| CS | 片选 | P2.1 |

改接线只需改 `main.c` 顶部五个宏（`OLED_PIN_SCK / MOSI / RES / DC / CS`）。

## 快速开始

### 编译（Linux）

```sh
sudo apt install sdcc          # 4.5.0，提供 sdcc/sdld
make COMPILER_DIR=/usr         # 自动探测无 i51-elf-ld 时走 sdld 链接
```

产物：`build/ECBMV3/ecbm.hex`（Intel HEX，约 7.2KB / 8K 预算）。

Windows/EIDE 用户：`COMPILER_DIR` 指向 EIDE 自带 sdcc 时走原 elf+objcopy 路径，
Makefile 已按 `wildcard` 自动探测，两条路都通。

### 烧录

STC89C52RC 串口 ISP（板上 USB-CDC 串口，或 USB-TTL 模块的 TX/RX 接 P3.0/P3.1）：

```sh
pip install stcgal
stcgal -P stc89 -p /dev/ttyACM0 build/ECBMV3/ecbm.hex
```

（`-a` 可让 stcgal 自动 DTR 断电重启；不行就手动冷启动。）

## ROM 预算（8K，重要）

加入 OLED 驱动后全量编译约 10.8KB，**超**。当前配置精打细算到 7623/8192：

- `ECBM_LIB/ecbm_core.h`：只开 `ECBM_DELAY_EN`、`ECBM_SOFTSPI_LIB_EN`、`ECBM_UART_LIB_EN`（仅用于配串口），timer/eeprom/iic 全 0；
- `device/oled.h`：仅 `OLED_SOFT_SPI_EN=1`，
  `OLED_DISPLAY_MODE_EN / OLED_PRINTF_EN / OLED_AUTO_INIT_EN / OLED_WINDOWS_EN` 全 0
  （每一项都是 1~3.5KB 的依赖链，尤其 `oled_printf` 会拉进 vsprintf/float）；
- **F6x8 字模裁剪**（`device/oled.c`）：全库 93 字符 558B → 只留 `空格 / : = 0-9 A-Z` 40 字符 240B，`oled_char` 带字符映射，缺字符当空格；
- **`ECBM_SOFT_SPI_DEV_API_EN=0`**：关掉 soft_spi 的 `soft_spi_init/set_pin`（无人用的结构体 API，省 ~600B）；
- **`ECBM_GPIO_READ_EN/IN_EN/TOGGLE_EN=0`**：SPI 路径用不到的 gpio_read/in/toggle（省 ~230B，`out/out_fast/toggle_fast` 保留）；
- 改代码后先看 `build/ECBMV3/ecbm.map` 的 CSEG/CONST 两行，**链接器限制的是 CSEG 结束地址+CONST ≤ 0x2000**，别把重依赖引回来。

## UART 调试通道（已迁移到本分支）

UART1 走 **P3.0(RXD)/P3.1(TXD)** 接板载 USB-CDC，9600 波特。上电打印三行状态：

```
ECBM OLED SPI MODE READY
PINS: SCK=P07 MOSI=P06 RES=P05 DC=P20 CS=P21
MODE4 128X64 PAGE-CLEAR OK
```

读取（烧录后约 10 秒内输出，软 SPI 慢，**读窗口要给 20 秒**）：

```sh
stty -F /dev/ttyACM0 9600 raw -echo
timeout 20 cat /dev/ttyACM0
```

实现要点（`main.c`，可关闭 `OLED_UART_LOG_EN=0`）：
- **89C52 没有 P_SW1 引脚映射 SFR**，库里 `ECBM_UART1_IO` 的切换设置是空操作，UART1 永远在 P3.0/P3.1；
- **发送用自制定节拍 putc**（写 SBUF + `delay_ms(2)`），不经过库的 `uart1_tx_buf`——那是 `xdata` 数组，89C52 无内部 xdata、板子未焊外部 RAM 时读写不可靠；
- 用库的 `uart_string`（中断缓冲发送）需要 `__interrupt(4)` 中断函数且有时序争态，不推荐。

## 已知坑（都踩过，别再踩）

1. **`oled_char/oled_set_pos` 是单字节写，不动 CS**——自己连续写之前必须
   `gpio_out(cs,0)` 配对，写完拉高。库内只有 `oled_init/oled_fill/oled_windows` 管 CS。
2. **底部雪花**：显存个别页没被显式写过会残留出厂垃圾。用 `main.c` 里的
   `oled_clear_all()`（每页 set_pos + 128 字节）逐页清，别只依赖 `oled_init` 尾部那次
   `oled_fill(0)`。
3. **OLED 上电比 MCU 慢会黑屏**：`oled_init` 前加 `delay_ms(200)` 等模块上电稳定。
4. **手机拍 OLED 有卷帘快门伪影**，照片会生成假条纹盖住真实内容——排障以人眼直接看为准。
5. 原工程 `#include "STDARG.H"` 大写，Linux（大小写敏感）下编译不过，已改为小写。
6. **软 SPI 很慢**：满屏填充（1024 字节）+ `delay_ms` 在 12T 模式下耗时可达数秒，
   上电到出画面约 3~10 秒，不是卡死（读串口日志窗口要给足 20 秒）。
7. **89C52 上 `xdata` 不可用**（无内部 xdata、板子未焊外部 RAM）——库里的
   `uart1_tx_buf`、`soft_iic` 之外任何 xdata 使用都可能随机失效。
8. **7pin SSD1306 模块有 SPI-only 硬件变体**：CS/DC 接地 + 裸 IIC 时序 + 全地址扫描
   均无 ACK 时，基本可判定模块阉割了 IIC 接口，果断用 SPI。

## 文档

- [`docs/oled-12864-spi.md`](docs/oled-12864-spi.md)：OLED 接入完整记录（接线、裁剪、
  烧录、7+1 步排查、踩坑教训）
- [`AGENTS.md`](AGENTS.md)：给后续维护者的 ROM 预算表与代码约定

## 致谢与来源

- fork from [gitee.com/ecbm/ecbm_library](https://gitee.com/ecbm/ecbm_library)
  （奈特的 ECBM 库，MIT）
- 本仓库在 sdcc 适配、STC89C52RC 寄存器隔离、8K ROM 裁剪、OLED 接入上的改动
  见 `oled-12864-spi` 分支的提交记录