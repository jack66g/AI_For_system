# AIKernel 原生桌面素材

2026-12-08 · 桌面体验修订的第一批设计资源。应用和壁纸由内置 ImageGen 生成，状态与动作符号为本次独立绘制。原生程序适配、色深和显隐以实际候选验收。

| 路径 | 用途和格式 |
| --- | --- |
| [alpine-dawn.png](alpine-dawn.png) | 「山湖晨光」壁纸原图，1672×941，RGB PNG；按接近 16:9 的工作区和 4:3 裁切验看 |
| [application-icons-source.png](application-icons-source.png) | 完整应用图标母图，1536×1024，含透明通道 |
| [apps/](apps/) | 六枚 128×128 透明 PNG。依次为 files、settings、terminal、ai-workspace、workspaces、pictures；从母图提取并统一外边距 |
| [status/](status/) | 七枚 24 px 视图单色 SVG，继承系统颜色。包含应用入口、键盘、通知、音量、网络、发送和录音 |
| [SHA256SUMS](SHA256SUMS) | 原图与导出共 15 项文件摘要 |

应用及状态图标按 16/20/24 px、深浅底色和实际焦点状态复核。壁纸按屏幕填充，通知展开时以适应方式显示同一画面，关闭恢复原构图。系统时钟、上下文圆环和通知角标由程序依据实时状态绘制。

## 生成提示词

### 应用图标母图

Use case: stylized-concept. Create one production sprite sheet of six original Linux desktop application icons for AIKernel on genuine transparent alpha. A precisely regular 3 columns by 2 rows grid, tile centers at 1/6, 1/2, 5/6 of width and 1/4, 3/4 of height, generous fully transparent gutters, no marks crossing cells. Row one left to right: a teal folded folder (Files), a clearly identifiable pale blue cog with a dark central opening (Settings), a graphite terminal window with a white chevron and small cursor mark (Terminal). Row two left to right: a turquoise four-point glint with a small orbit dot on a violet rounded tile (AI workbench), two overlapping rectangular blue frames with one simple corner highlight (Workspaces), a stylized mint mountain silhouette with a small moon on a blue picture tile (Pictures). Each silhouette must read at 24 pixels. Use simple crisp handmade shapes, one interior accent per icon, restrained mineral blue and teal palette, slight shading confined to icon shape, a consistent silhouette size and depth. Isolated objects with clear transparent margins. No shadow outside silhouette, text, letters, captions, visible cell lines, background panels, desktop screenshot, mockup, or brand imitation. Landscape sprite sheet.

### 壁纸

Use case: photorealistic-natural. Generate a wide desktop wallpaper master for AIKernel, preferably 16:9 and at the highest landscape resolution supported. Photographic view of a quiet, glacial-blue lake and far mountain ridgeline in early morning, alpine basin, soft natural haze, realistic restrained mineral-blue and cyan palette with a single soft warm light break. Center the characteristic mountain and its reflection so it remains visible on both 16:9 and 4:3 crops; keep the left and right outer thirds soft and uncluttered, and preserve a mostly dark, quiet lower band for a system taskbar. Natural fine texture, refined realistic photo, clean balanced composition. Edge-to-edge photograph, no UI, text, widget, graphic overlay, logo, border, people or buildings.
