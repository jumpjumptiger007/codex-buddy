<p align="right">
  <strong>简体中文</strong> · <a href="README.md">English</a>
</p>

# 资源目录（Assets）

本目录集中存放可复用的资源（字库、图片、音乐等），按资源类型分子目录管理。每个资源放在其类型对应的子目录，并记录放置路径、命名方式、集成方式与来源/许可。二进制资源（字体、图片、音频）不属于纯 markdown 文档，请勿与文档混放。涉及版权/授权的资源需注明来源与许可。

## 字库（fonts）

可复用的字库文件与生成的字库源码放在 `fonts/`。

- 命名要能反映字族、字重、字级与格式。
- 记录来源、许可、字符范围、转换命令与目标放置路径。
- 添加字库前评估 Flash 与内部 RAM 影响；ESP32-C3 无 PSRAM。
- 不提交许可不允许分发的字库。

## 图片（images）

可复用的源图与生成的显示资产放在 `images/`。

| 文件 | 尺寸与格式 | 用途与来源 |
| --- | --- | --- |
| [`images/home.jpg`](images/home.jpg) | 3840 × 2160，JPEG | 嵌入中英文项目 README 的产品主图，突出 AI Passport 产品形象与开放、人人可创作的理念。 |
| [`images/readme-hardware-specs.png`](images/readme-hardware-specs.png) | 2172 × 724，PNG RGBA | 保留为可选技术参考图，不再用于首页主视觉。于 2026-09-17 使用内置图像生成工具为本仓库生成；已根据文档中的硬件能力契约核对图中的六项标签与参数。 |
| [`images/logo-wordmark.png`](images/logo-wordmark.png) | 1648 × 336，PNG RGBA | 从仓库原始 `images/logo.png` 中精确裁切并去除背景的黑色字标；用于中英文项目 README 的浅色主题。 |
| [`images/logo-wordmark-dark.png`](images/logo-wordmark-dark.png) | 1648 × 336，PNG RGBA | 提取字标的白色版本；README 使用 `<picture>` 在 GitHub 深色主题下显示。 |
| [`images/codex-body/offline.png`](images/codex-body/offline.png)、`idle.png`、`working.png`、`attention.png`、`done.png` | 每张 240 × 320，PNG RGB | 用户提供并明确授权在本仓库使用的 Codex Body 冻结产品美术素材。来源为用户提供的产品素材，不主张第三方许可。状态映射：OFFLINE→offline、IDLE→idle（图片上的文字为“Ready”）、WORKING→working、ATTENTION→attention、DONE→done。 |

- 使用描述性命名，并记录尺寸、像素格式、转换步骤与目标路径。
- 优先采用适合 240 × 320 RGB565 显示的格式，并纳入 Flash 与内部 RAM 考量。
- 许可允许时保留可编辑源文件，并记录来源与许可。
- 图片中不得包含设备二维码秘密、凭证或个人数据。

五张 240 × 320 源 PNG 均为用户提供的 Codex Body 产品美术素材，并已明确授权
在本仓库使用；不主张第三方许可。素材保留五种冻结的生命周期场景。仅对电池
状态区 `(x=192, y=8, 33×21)` 和底部提示区 `(x=71, y=300, 98×12)` 进行了有限的
文案修改：底部现显示“VIEW ONLY”，顶部状态区
不再暗示设备正在显示实时电量。

通过以下命令复现有限的美术修改：

```bash
python3 tools/edit_codex_body_microcopy.py
```

然后通过以下命令将源 PNG 转换为生产资源：

```bash
python3 tools/generate_codex_body_assets.py
```

无外部依赖的确定性转换工具会验证输入为 240 × 320、8 位 RGB、非交错
PNG，并生成 `main/generated/codex_body_*.rgb565`，采用 LVGL 9.5
`LV_COLOR_FORMAT_RGB565` 所用的小端 RGB565 字节顺序。每张只读帧占
153,600 字节；五张嵌入 Flash 共占 768,000 字节（750 KiB）。UI 直接引用
Flash 中的嵌入数据，不在 RAM 中保留全屏可变图像帧。界面保留六个 LVGL 对象：
根、背景图、两个配额条和两个紧凑的配额读数。读数使用 8 px UNSCII 像素字库，
只显示数据源提供的剩余百分比（数据不可用或无效时显示 `--`）。两个固定文本
缓冲区总计占 32 字节；配额条在常规 LVGL 绘制路径中渲染，不使用全屏画布。

## 音乐与音效（music）

可复用的音乐与音效源码放在 `music/`。

- 记录来源、许可、采样率、位深、声道、转换命令与目标路径。
- 与当前 BSP 音频路径匹配时优先采用 16 kHz、16 位单声道 PCM。
- 嵌入音频前评估 Flash 与内部 RAM 成本；长录音应流式或分块。
- 无再分发许可不提交媒体文件。
