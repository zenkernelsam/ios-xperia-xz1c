# reference/ — 从原始分发目录抢救出来的内容

`~/Desktop/072 Project_NeetAndAngel/` 已完成清理：游戏资源早已完整解包到 `game/`，
需求文档已归档为 `docs/ARCHIVE_SOURCE_HANDOVER.md`，其余为可再获得的运行时文件。
本目录保留其中**不可再生或涉及许可**的小文件。

## game_dist/ — 原始分发包里的文件原件

| 文件 | 说明 |
|---|---|
| `LICENSE` | TyranoScript 的 MIT 许可。**引擎已随 App 分发，保留许可是合规要求** |
| `readme.txt` | TyranoScript V5.20 官方 readme |
| `初めにお読み下さいV136.txt` | 游戏作者的日文说明（V136 版，即 asar 内那一版） |
| `version` | 分发包版本标记 |

## 玩家旧存档（本地保留，**不入库**）

| 文件 | 说明 |
|---|---|
| `bambiproject_sf.sav` | 桌面版的系统存档（约 14 KB） |
| `bambiproject_tyrano_data.sav` | 桌面版的槽位存档（约 2.6 KB） |

这两个是**个人数据**，所以被 `.gitignore` 排除、不进入版本库，仅在本机保留。

若将来实现 [`docs/DECISION_LOG.md`](../docs/DECISION_LOG.md) 决策 16 里记的
「原生存档桥」，它们可作为导入素材——`.sav` 与 TyranoScript 的 `file` 存档格式一致。

## 没有保留在这里的东西（以及为什么没关系）

| 内容 | 体积 | 说明 |
|---|---|---|
| `resources/app.asar` | 5.8 GiB | 游戏数据的原始来源。**已删除**，理由与恢复路径见下方专节 |
| Electron 运行时（`NeetAndAngel.exe`、各 `*.dll`、`*.pak`、`locales/`、`swiftshader/` 等） | 约 130 MB | 只用于在桌面运行该游戏；游戏本体在 Windows 机器上另有完整一份 |
| `update_tmp/` | 719 MB | 游戏更新器的临时目录，已核实内容冗余（asar 内的引擎文件完好），删后游戏下次更新会自行重新获取 |
| `tools/transcode_audio.sh` | 2 KB | 已随工程复制并使用（原件在 macOS 上不可用，见决策 3） |

## 关于删掉 `resources/app.asar`

它是本机唯一一份未经处理的游戏原件（5.8 GiB），因此在清理桌面目录时**先保留**，
等 Windows 回传的替换资源合并并验证通过后才删除——现已完成，故已删除。
删除前确认过：合并已通过全量服务审计（6084/6084）、浏览器冒烟、深度验证，
并**实测确认回退后的 `.mp4` 能正常解码播放**（见
[`../docs/VERIFICATION_REPORT.md`](../docs/VERIFICATION_REPORT.md) §7.9–7.10）。

游戏数据现在共有**三份**，不存在单点丢失：

1. `game/`（本机，3.4 GiB，已完成合并与验证）；
2. Windows 机器上的原始安装（回传所依据的那一份）；
3. iPhone 上 App 的 Documents 目录（部署后）。

### 若日后仍需要那份 asar

先核对手上的 asar 是不是同源——本工程的构建基准为：

```
字节数 : 6215647786
sha256 : c0582850d41e3950dae894293d9397d77b8d6b90b863d7d4f10b45602c5eb7b9
```

核对：`shasum -a 256 app.asar`（Windows 用 `certutil -hashfile app.asar SHA256`）。

> asar 头部有一个可直接判定的完整性特征：数据区**完全连续、无空洞**，
> 即「所有条目 size 之和 = 文件体积 − 头部长度」。本份 asar 的头部长度为
> 331992 字节，登记 6294 个文件，size 之和 6215315794（差额正好是头部）。
> 用 `python3 tools/asar_tool.py info <asar>` 可打印这些数字。

对不上就说明不是同一份资源：**不要拿去重建或与现有 `game/` 混用**，
两侧版本不同的视频/音频混在一起会很难定位。参见
[`../HANDOVER_WINDOWS_VIDEO_SLIM.md`](../HANDOVER_WINDOWS_VIDEO_SLIM.md) §4 的对账要求。

## 若日后需要从零重建 `game/`

按 [`README.md`](../README.md) 的「从零重建」执行即可，唯一的外部依赖是
**一份 `resources/app.asar`**（与本工程同源的那一份，指纹见上）。
重建顺序为：解包 → 音频转码 → Tier A 瘦身 → 合并回传资源。

## 本次构建所用的 asar 指纹（供日后核对是否为同一份）

```
路径   : ~/Desktop/072 Project_NeetAndAngel/resources/app.asar   （仅保留此文件）
字节数 : 6215647786
sha256 : c0582850d41e3950dae894293d9397d77b8d6b90b863d7d4f10b45602c5eb7b9
```

核对命令：

```bash
shasum -a 256 resources/app.asar   # 或 Windows 上 certutil -hashfile app.asar SHA256
```

对不上就说明不是同一份资源：**不要直接拿去重建或与现有 `game/` 混用**，
两侧版本不同的视频/音频混在一起会很难定位。参见
[`HANDOVER_WINDOWS_VIDEO_SLIM.md`](../HANDOVER_WINDOWS_VIDEO_SLIM.md) §4 的对账要求。

> asar 头部有一个可直接判定的完整性特征：数据区**完全连续、无空洞**，
> 即「所有条目 size 之和 = 文件体积 − 头部长度」。本份 asar 的头部长度为
> 331992 字节，登记 6294 个文件，size 之和 6215315794（差额正好是头部）。
> 用 `python3 tools/asar_tool.py info <asar>` 可打印这些数字。
