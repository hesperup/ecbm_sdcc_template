# AGENTS.md — ecbm_sdcc_template

STC89C52RC（QX-MINI51 板）+ SDCC 的 ECBM 库工程。**给后续维护者的快速上下文**，细节见 `docs/oled-12864-spi.md`。

## 芯片与工具链

- 芯片：**STC89C52RC**（经典 8051，8K Flash）。`ECBM_LIB/ecbm_reg.h` 里 `ECBM_MCU_89C52=1`
  就是为它加的隔离开关（STC8 专属 SFR 在那时全部旁路）。
- Linux 构建：`apt install sdcc` 后 `make COMPILER_DIR=/usr`（Makefile 自动探测
  i51-elf-ld 不存在时走 sdld 回退）。Windows/EIDE 用户照原样用。

## ROM 预算（8K，重要）

加入 OLED 驱动后全量编译约 10.8KB，**超**。当前配置精打细算到 7065/8192：

- `ECBM_LIB/ecbm_core.h`：只开 `ECBM_DELAY_EN`、`ECBM_SOFTSPI_LIB_EN`，
  uart/timer/eeprom/iic/spi 全 0。
- `device/oled.h`：`OLED_SOFT_SPI_EN=1` 其余协议/功能开关全 0
  （`OLED_DISPLAY_MODE_EN`/`OLED_PRINTF_EN`/`OLED_AUTO_INIT_EN`/`OLED_WINDOWS_EN`）。
- `device/oled.c`：F6x8 字模与 `oled_char` 无条件编译（OLED 显示基础），
  `oled_printf` 需 `OLED_PRINTF_EN && ECBM_PRINTF_EN` 双开；
  `oled_auto_init`/窗口三件套由开关包住。
- 改代码后先看 `build/ECBMV3/ecbm.map` 的 CSEG 行，别再把 `oled_printf`
  之类的重依赖引回来（一个 `%f` 就是 2KB）。

## 代码约定

- `oled_char`/`oled_set_pos`/`oled_write` 是**单字节写，不动 CS**。自己连续写之前
  必须 `gpio_out(cs_pin,0)` 配对，写完拉高。这是接入时最容易踩的坑。
- 新接外设：在 `main.c` 顶部集中定义引脚宏（现有 OLED 五个宏是范例），不要散落。

## 已验证 / 未验证

- 已验证：Linux + apt sdcc 4.5.0 下 `make COMPILER_DIR=/usr` 编译链接通过，
  产物为标准 Intel HEX（0x00AB~0x1C40）。
- **未上机验证**：写固件时宿主机未枚举到串口设备，屏幕实际显示效果
  （尤其显示模式参数 4）需要烧录后目视确认，排查顺序见 docs 第 7 节。