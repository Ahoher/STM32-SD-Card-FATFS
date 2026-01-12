# STM32 SD卡读写项目 - 硬件SPI + FATFS

基于STM32F103C8T6标准库的SD卡读写项目，使用硬件SPI接口和FATFS文件系统。

[移植说明](移植说明.md) | [编译说明](编译说明.txt)

## 项目特性

- ✅ STM32标准库 (非HAL库)
- ✅ 硬件SPI1接口 (18MHz)
- ✅ SD卡读写支持 (SDHC/SDXC)
- ✅ FATFS文件系统集成
- ✅ 文件创建、读取、写入、追加
- ✅ 持续数据记录功能

## 硬件连接

| SD卡引脚 | STM32引脚 | 功能 |
|---------|----------|------|
| CS      | PA4      | 片选 |
| SCK     | PA5      | SPI时钟 |
| MISO    | PA6      | 主设备输入 |
| MOSI    | PA7      | 主设备输出 |

| 串口引脚 | 功能 | 波特率 |
|------|------|--------|
| PA9  | TX   | 115200 |
| PA10 | RX   | 115200 |

## 快速开始

1. 使用Keil MDK打开 `Project.uvprojx`
2. 确保包含路径包含所有必要目录
3. 编译并下载到开发板
4. 连接SD卡模块并复位运行

## 项目结构

```
.
├── FATFS/              # FATFS文件系统
├── Hardware/           # 硬件驱动 (SPI, SD卡)
├── User/               # 用户代码 (main, FATFS接口)
├── Library/            # STM32标准库
├── Start/              # 启动文件
├── System/             # 系统相关
├── Project.uvprojx     # Keil项目文件
├── README.md           # 本文件
├── 移植说明.md         # 详细移植文档
└── 编译说明.txt        # 编译指南
```

## 预期输出

程序启动后通过串口输出测试结果：
```
=== STM32F103 SD Card Project ===
Standard Library + FATFS
=== SPI1初始化成功 ===
=== SD Card Initialization Test ===
✓ SD Card Initialized Successfully!
  SD Type: SDHC
=== FATFS Test ===
✓ FATFS Mounted Successfully!
=== Starting Continuous Write Test ===
Written to log_0.txt: 0
```

## 技术说明

- **SPI模式**: 主模式，模式0 (CPOL=0, CPHA=0)
- **初始化时钟**: 390kHz (低速)
- **工作时钟**: 18MHz (高速)
- **FATFS版本**: R0.14b
- **扇区大小**: 512字节

## 文档

详细说明请参考：
- [移植说明.md](移植说明.md) - 完整的技术移植文档
- [编译说明.txt](编译说明.txt) - 编译和烧录步骤

## 许可证

开源项目，可自由使用和修改。