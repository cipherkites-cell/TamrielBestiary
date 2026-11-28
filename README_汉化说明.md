# Tamriel Bestiary v1.0.0 — 简体中文汉化（源码级）

## 结论：这是硬编码模组，`en.json` 只覆盖 4 条

`src/Localization.h` 走的还是 `Tr(key, "English fallback")` 那一套：

- `en.json` 只有 4 个键：`ui.title` / `ui.close` / `tab.codex` / `tab.settings`；
- 全工程 `Tr(` 调用 **4 处**（`grep -c 'Tr(' src/*.cpp` 可复现）；
- 其余界面文案、28 个物种的全部图鉴正文（栖息地、威胁评级、弱点、炼金、战利品、传说、战术、大师札记）、通知文案、称号，全部是 `.cpp/.h` 里的字符串字面量，**没有 key**。

所以补 json 补不动，必须改源码。本包就是改完源码的版本。

## 改动清单

| 文件 | 改动 |
|---|---|
| `src/BestiaryData.h` | 7 个分类名、5 级精通名、28 个物种 × 10 个文本字段（约 277 条）全部译为中文；`key`、`plate_*.jpg`、`Plugin.esp\|0x...` 等标识与文件名保持原样；抗性数值一行未动 |
| `src/BestiaryUI.cpp` | 58 条界面文案（标题、页签名、空状态、字段标签、三套预设、设置页全部控件、悬浮卡文案、热键提示）中文化；格式符 `%s/%d/%.0f/{}` 全部按原序保留 |
| `src/BestiaryManager.cpp` | 6 个猎人称号、4 条游戏内通知、模组物种卡片文案、大师记录、未载生物等 28 条中文化 |
| `src/Config.h` | `language` 默认由 `"en"` 改为 `"zh_CN"` |
| `dist/Data/SKSE/Plugins/TamrielBestiary/Translations/` | 放入原始 `en.json` 与 `zh_CN.json`（4 键中文） |

### 字体三处必须改的地方（不改会出方块字或缺字）

`BestiaryUI.cpp` 的 `InitThemeAndFonts()`：

1. **CJK 合并改为无条件开启**
   原逻辑 `wantCjk = lang.starts_with("zh") || ...` 依赖配置项正确，一旦 ini 里没有 `language` 或写成 `cn`、`Chinese`，中文就整片变方块。现改为 `const bool wantCjk = true;`。

2. **字形范围由 `GetGlyphRangesChineseSimplifiedCommon()` 换成自建全表**
   `kCjkFullRanges`：`0x0020-0x00FF`、`0x2000-0x206F`、`0x3000-0x303F`、`0x4E00-0x9FFF`、`0xFF00-0xFFEF`。简体常用字表只有 2500 字，图鉴里“锭、陲、盔、枭”这类字会缺。

3. **过采样 2×2 → 1×1，并 `io.Fonts->TexDesiredWidth = 8192`**
   两个字号 × 全汉字范围 × 2×2 过采样会把 ImGui 图集撑爆（纹理上限 8192），表现为部分字变空白。

合并字体的候选链未动：`msyh.ttc` → `simhei.ttf` → `meiryo.ttc` → `malgun.ttf`，Windows 中文系统首选微软雅黑。

## 编译

源码结构未改，照官方方式即可（`CMakeLists.txt`、`compat/windowsx.h`、`tools/build_tamriel_bestiary.ps1` 原样保留）：

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

产物放 `Data/SKSE/Plugins/`，语言文件按 `dist/` 里的路径放。

## 已知限制

- 本汉化在 Linux 环境完成，**未用 MSVC 编译过**；已用 `g++ -std=c++23 -fsyntax-only` 单独校验 `BestiaryData.h`（28 条数据 + 全部中文串）通过，`BestiaryUI.cpp` / `BestiaryManager.cpp` 的改动均为纯字符串替换，另做了格式符一一比对（0 处不一致）。
- 技术日志（`TamrielBestiary: ...` 的 spdlog 输出）保留英文，便于对照上游 issue 排查，不影响游戏内界面。
- 品牌与专名保留原文：`Mihail`、`SIC`、`Vigilant`、`Requiem`、`Know Your Enemy`。
- 译名依游戏官方中文：《上古卷轴5》本体名词（尸鬼、龙祭司、锻莫、雪精灵、鸦鬼婆、迪德拉、树精、泥沼蟹、角鲸、雪鼠、冰噬蜘蛛、查鲁斯）与 NPC/地名沿用官方译法。

## 术语对照（节选）

龙（都夫）、骷髅龙、尸鬼、龙祭司、骷髅与骨行者、吸血鬼与夜之主、幽魂之母与幽影、灰烬魔、巨魔与霜巨魔、巨人、猛犸、剑齿虎、洞穴熊与雪熊、狼与冰狼、冰噬蜘蛛、查鲁斯与查鲁斯猎手、泥沼蟹/角鲸/雪鼠、锻莫蜘蛛与球体、锻莫百夫长、石像鬼、火焰/霜/风暴元素、德雷莫拉与追寻者、树精与大地之母、鸦鬼婆、雪精灵与暗影大师、冰魂/狼人/瑞克林。

精通阶：未研习 → 一阶·已追踪 → 二阶·已研习 → 三阶·老练 → 四阶·大师。
猎手之锋（Hunter's Edge）、战争迷雾（Fog of War）、实时采样（Live Sampled）。
