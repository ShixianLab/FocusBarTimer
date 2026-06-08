# FocusBarTimer · 进度条定时器

> 🎯 **用进度条感知时间，用专注对抗焦虑**
>
> *Feel time with a progress bar — fight anxiety with focus.*

一款极简主义的倒计时器。没有数字跳动的紧迫感，只有 **10 颗全彩 LED** 组成的进度条，让你在专注中感受时间的流淌。

A minimalist countdown timer. No anxious digits — just 10 full-color LEDs forming a progress bar, letting you feel time flow as you focus.

[![License](https://img.shields.io/badge/license-CC%20BY--NC%204.0-blue.svg)](LICENSE)
[![Firmware](https://img.shields.io/badge/firmware-v3.4.0-green)](https://github.com/ShixianLab/FocusBarTimer)
![Platform](https://img.shields.io/badge/platform-PY32F002B-orange)
![LED](https://img.shields.io/badge/LED-WS2812%20×10-brightgreen)

---

## ✨ 项目亮点 / Highlights

| 亮点 | 说明 |
|------|------|
| 🎨 **极简美学** | 无数字显示，纯 LED 进度条可视化，看灯光就知道还剩多少时间 |
| 🖼️ **可换浮雕面板** | LED 透光面板卡扣可拆换，3D 打印透光浮雕图案，个性化无上限 |
| 🎵 **多彩灯效** | 渐变 / 呼吸 / 脉冲 / 流星多种效果，5 种键位对应 5 套配色方案 |
| 🔋 **便携供电** | 支持 USB 5V 和锂电池双供电，带电池电量检测 |
| 💤 **超低功耗** | 空闲 30 秒自动进入 STOP 模式，按键即唤醒，待机 ≈2μA |
| 🔔 **智能提醒** | 蜂鸣器音效提醒 + LED 闪烁预警，可静音 |
| 🔦 **手电筒** | 一键全亮白光，应急照明 |
| 📦 **全栈开源** | 硬件（PCB + 原理图）+ 固件（C 源码）+ 外壳（3D 模型）全部开源 |
| 💰 **极低成本** | 国产 MCU + 通用元器件，单套物料成本 ¥20~45 |
| 📱 **手机锁收纳盒** | 配套 3D 打印收纳盒，放手机 + 定时器堵头，堵上自动启动，拿开自动停止 |

---

## 🎬 项目展示 / Demo

<!-- TODO: 替换为实际图片/视频链接 -->
![效果展示](docs/images/demo.gif)

> 📺 视频演示：[B站](https://space.bilibili.com/) *(即将上线)*

---

## 📋 功能总览 / Features

### 核心功能

- **10 颗 WS2812 RGB LED 进度条** — 逐颗点亮，颜色随进度从起始色渐变为结束色
- **5 档预设时长** — 5 / 10 / 15 / 25 / 30 分钟，配合 LED 数量灵活设定
- **双模式计时** — 单次计时 / 专注⇄休息循环模式（番茄钟）
- **自定义时长** — 通过设置模式自由调整每颗按键的专注/休息 LED 数量
- **两种 LED 效果** — 进度条逐颗点亮 / 流星拖尾流动，专注中一键切换
- **智能提醒系统** — 专注结束 5 秒呼吸灯过渡 + 休息结束红色脉冲 + 音效提醒
- **电量可视化** — 开机时 LED 闪烁显示电池电量（绿色 = 充足，红色 = 低电）
- **手电筒模式** — 双击任意键，10 颗 LED 全亮白光，应急照明
- **📱 手机锁收纳盒** — 定时器塞进收纳盒，按键被压下 → **自动开始专注**（默认番茄钟 25min+5min）。拔出来 → 按键松开 → **自动停止**。手机放进去、定时器堵上，多一层物理阻碍，手痒刷手机的冲动就被挡在外面

### 交互操作

| 操作 | 按键方式 | 说明 |
|------|---------|------|
| 启动专注 | 短按任意键 | 启动对应时长的专注倒计时 |
| 切换灯效 | 专注中短按 | 进度条 ↔ 流星效果切换 |
| 跳过阶段 | 过渡/休息中短按 | 跳过当前过渡或休息阶段 |
| 暂停计时 | 专注中双击 | 暂停并进入手电筒，再按恢复 |
| 退出专注 | 长按任意键 | 强制退出，回到空闲 |
| 进入设置 | 空闲时长按 | 进入该按键的时长设置模式 |
| 手电筒 | 空闲中双击 | 全亮白光，按任意键退出 |
| 切换声音 | 三击任意键 | 开启/关闭提示音（Flash 记忆） |
| 手机锁收纳盒 | 塞入收纳盒 | 塞进去按键全压下 → 自动启动番茄钟；拔出来按键全松 → 自动停止 |

---

## 🔌 硬件规格 / Hardware Specs

| 参数 | 规格 |
|------|------|
| 主控芯片 | PY32F002B (Cortex-M0+ @ 24MHz，普冉半导体) |
| LED | 10 × WS2812/SK6812 RGB 全彩灯珠（SPI 协议驱动） |
| 按键 | 5 × 轻触开关，硬件上拉，低电平有效 |
| 蜂鸣器 | 压电式无源蜂鸣器（TIM1 PWM 驱动） |
| 电池检测 | ADC 检测（2K:1K 分压，片内 2.048V 参考） |
| 供电接口 | USB Type-C (5V) |
| 电池 | 3.7V 锂电池（支持充放电管理） |
| 充电 | TP4056 / 同系列充电管理 IC |
| 低功耗 | STOP 模式 (≈2μA)，EXTI 事件唤醒 |
| 外壳 | 3D 打印 PLA/PETG，透光面板卡扣可拆换 |
| PCB 设计 | 立创 EDA 专业版 |

---

## 🖼️ 可更换透光浮雕面板 / Swappable Diffuser Panel

FocusBarTimer 的 LED 透光面板是**单件式结构**，由上盖压住固定，上盖徒手可拆，换面板很方便：

- **免工具更换** — 拆下上盖 → 换面板 → 盖回上盖，几秒完成
- **透光浮雕片** — 用 Bambu Studio「创客实验室 → 透光浮雕生成器」生成（尺寸 94mm×19mm，外边距 0），上传任意图片即可变身浮雕，嵌入透镜框架合并为一个整体打印
- **完全自定义** — 换一片面板 = 换一个主题，工作 / 学习 / 冥想，不同场景配不同面板

> 💡 详细制作步骤见 [MakerWorld 项目页](https://makerworld.com.cn/zh/models/2314949-jin-du-tiao-ding-shi-qi-wai-ke)。欢迎将你的专属面板设计分享到社区！

---

## 📱 手机锁收纳盒 / Phone Lock Box

**把定时器塞进收纳盒，专注自动开始。拔出来，自动停止。**

这个设计源于一个真实的痛点：**专注时总是下意识拿起手机**。

用法很简单：
1. 手机放进盒子
2. 定时器往盒子开口一塞 — 所有按键被压下 → **自动开始番茄钟**（按键1预设，默认 25min+5min）
3. 专注结束，拔出定时器 — 按键全松 → **自动退出**

盒子尾部留了充电口，手机可以边充电边「关禁闭」。消息照样弹，但你就是拿不到。

> 🧠 不是锁死你，是给你那几秒钟的冷静期——足够让你的理智按住冲动，重新聚焦。

---

## 🗂️ 仓库结构 / Repository Structure

```
FocusBarTimer/                      ← 本仓库根目录
├── Firmware/                       # 固件源码（Keil MDK 工程）
│   ├── APP/                        #   应用层（状态机、主程序、模式逻辑）
│   ├── BSP/                        #   板级支持包
│   ├── Module/                     #   硬件驱动（LED / 按键 / 蜂鸣器 / ADC / 定时器）
│   ├── Libraries/                  #   第三方库（CMSIS + HAL）
│   └── Project/                    #   Keil MDK 工程文件 (.uvprojx)
├── hardware/                       # PCB 硬件设计文件
│   └── ProDoc_开源优化版.epro2     #   立创 EDA 工程（可直接导入打样）
├── mechanical/                     # 结构设计文件
│   ├── 主壳体.STEP                 #   主外壳（STEP 格式，通用）
│   ├── 后盖板.STEP                 #   后盖（STEP 格式）
│   ├── 透镜-中空.STEP              #   透光面板框架，浮雕片嵌入此件
│   ├── 透光面板.STEP               #   可更换透光浮雕面板（STEP，可二次设计）
│   ├── 进度条定时器-外壳.3mf      #   预切片文件（Bambu Studio）
│   └── 收纳盒.STEP / .3mf           #   手机锁收纳盒（堵头自动启动/拔开自动停止）
├── docs/                           # 文档
│   ├── USER_GUIDE.md               #   使用说明
│   └── BUILD_GUIDE.md              #   复刻教程（从零到一）
├── README.md                       # 本文件
└── LICENSE                         # 开源协议 (CC BY-NC 4.0)
```

---

## 🚀 快速开始 / Quick Start

| 需求 | 入口 |
|------|------|
| 📖 了解产品功能 | [docs/USER_GUIDE.md](docs/USER_GUIDE.md) |
| 🔧 自己动手复刻 | [docs/BUILD_GUIDE.md](docs/BUILD_GUIDE.md) |
| 🖨️ 打印外壳 | [MakerWorld](https://makerworld.com.cn/zh/models/2314949-jin-du-tiao-ding-shi-qi-wai-ke) — 下载 3MF 一键切片打印 |
| 🔌 打板 PCB | `hardware/ProDoc_开源优化版.epro2` — 用立创 EDA 打开后直接在线下单 |
| 💻 编译固件 | Keil MDK 打开 `Firmware/Project/` 下的 `.uvprojx` 工程编译烧录 |
| 🔌 硬件开源 | [立创 EDA 开源社区 - OSHWHub](https://oshwhub.com/) |

---

## 📐 LED 配色方案 / Color Schemes

```
┌────────┬────────┬────────┬──────────┬─────────┐
│  5min  │ 10min  │ 15min  │  25min   │  30min  │
│ 绿→柠檬│  青→青 │  金→橙 │ 玫红→珊瑚│ 靛蓝→紫 │
│ 按键 1 │ 按键 2 │ 按键 3 │  按键 4  │  按键 5 │
└────────┴────────┴────────┴──────────┴─────────┘
  ← 短时专注                              长时专注 →
```

每颗按键有独立的起始色和结束色，倒计时过程中 LED 从起始色平滑渐变到结束色。

---

## 🔗 资源导航 / Resources

| 资源 | 链接 |
|------|------|
| 💻 固件源码 | [GitHub](https://github.com/ShixianLab/FocusBarTimer) · [Gitee](https://gitee.com/shixianlab/focus-bar-timer) |
| 🔌 PCB 硬件 | [立创 EDA 开源社区 (OSHWHub)](https://oshwhub.com/) |
| 🖨️ 3D 打印外壳 | [MakerWorld](https://makerworld.com.cn/zh/models/2314949-jin-du-tiao-ding-shi-qi-wai-ke) |
| 🎬 视频演示 | [B站](https://space.bilibili.com/) *(即将上线)* |
| 🛒 购买成品 | 不想自己折腾？淘宝/闲鱼搜 **「石弦工坊」**，提供 PCBA（开箱即用）和 PCBA+外壳套餐，外壳可选常规款或定制浮雕面板 |

---

## 🤝 参与贡献 / Contributing

欢迎提交 Issue 和 Pull Request！

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交变更 (`git commit -m 'Add some AmazingFeature'`)
4. 推送分支 (`git push origin feature/AmazingFeature`)
5. 提交 Pull Request

Issues、功能建议、Bug 反馈都非常欢迎。

---

## 📄 开源协议 / License

本项目采用 **CC BY-NC 4.0（知识共享 署名-非商业性使用 4.0 国际）** 协议。

- ✅ **允许**：个人使用、学习、修改、分发
- ✅ **允许**：非商业性二次创作（需保留署名）
- ❌ **禁止**：用于商业目的（包括销售成品或衍生品）

如需商业使用，请通过 [GitHub Issues](https://github.com/ShixianLab/FocusBarTimer/issues) 与作者联系协商。

详见 [LICENSE](LICENSE) 文件。

---

## 🙏 致谢 / Acknowledgements

- 灵感来源：[FocusBar](https://github.com/StuckAtPrototype/FocusBar) by StuckAtPrototype
- MCU 厂牌：[普冉半导体 (Puya Semiconductor)](https://www.puyasemi.com/)
- 工具链支持：Keil MDK-ARM · 立创 EDA · MakerWorld

---

<p align="center">如果这个项目对你有帮助，请给一个 ⭐ Star！</p>
<p align="center">If this project helped you, please give it a ⭐ Star!</p>
<p align="center">Made with ❤️ by ShixianLab</p>
