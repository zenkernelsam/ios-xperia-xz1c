# DecryptedIPA — iOS App 砸壳（脱壳）项目 & 教学

把 App Store 加密的 iOS App 解密成可安装 / 可分析的形式（TrollStore 风格的 `.tipa`）。

- 验证环境：越狱 iPad（**Dopamine 无根** / iOS 16.3 / arm64e），操作机为 Mac。
- 成品示例：`ScannerPro_8.27.2_砸壳.tipa`（Readdle Scanner Pro 8.27.2）。

---

## 1. 原理（为什么要「砸壳」）

App Store 下发的 App，其 Mach-O 主程序的 `__TEXT` 被 **FairPlay 加密**：在 `LC_ENCRYPTION_INFO(_64)` 里 `cryptid=1`，`cryptoff` / `cryptsize` 标出被加密的字节范围。

- 这段内容**只有在设备上、进程真正跑起来时**，内核才会用设备密钥解密到内存。
- 因此磁盘上的二进制无法离线解密，必须在设备上 attach 运行中的进程，把 `[cryptoff, cryptoff+cryptsize)` 这段内存读出来。

「砸壳」就是：

1. attach 到运行中的进程；
2. 读出被声明为加密的那段内存（此时已是明文）；
3. 回填到磁盘二进制，并把 `cryptid` 置 `0`；
4. 打包成 `Payload/<App>.app/…` 的 zip，后缀换成 `.tipa` —— 即 TrollStore 能装的格式。

> 安装用 TrollStore / 重新签名即可；本项目只负责产出一份**完全解密**的 `.tipa`。

---

## 2. 目录结构

```
DecryptedIPA/
├── README.md                      ← 本教学
├── .gitignore
├── <App>_<ver>_砸壳.tipa          ← 产物
└── tools/
    ├── .venv/                     ← 本机虚拟环境（frida 等）
    └── frida-ios-dump/            ← 上游工具 + 本项目适配
        ├── dump_local.js          ← 适配版 agent：直接经 frida 回传内存字节
        ├── dump_local.py          ← 适配版驱动：回填本机副本 + 打包 .tipa
        ├── dump.js / dump.py      ← 上游原版（对照参考）
        └── requirements.txt / process.sh / LICENSE / README.md
```

---

## 3. 前置条件

1. 越狱设备可 SSH：`ssh root@<设备IP>`（本文档示例 `192.168.64.1`，密码 `cisco`）。
   - iPad 越狱后跑 macOS 虚拟机时，宿主机网关通常就是设备本身。
2. Mac 侧有 Python 3。
3. **frida 的 host 版与 device 版必须同版本**（本项目锁定 `17.22.0`）。
   - ⚠️ frida 的 GitHub release **不提供 iOS 版 `frida-server`**；iOS 的 server 只发在 Cydia 源 `https://build.frida.re` 的 `.deb` 里。

---

## 4. 完整步骤

### 4.0 建虚拟环境

```bash
cd DecryptedIPA/tools
python3 -m venv .venv
.venv/bin/pip install "frida==17.22.0"
```

### 4.1 取设备端 `frida-server`（从 deb 抽取，**不安装**）

`build.frida.re` 的 iOS 源只挂最新版。数据包是**无根（rootless）布局**，目标路径在 `/var/jb`：

```
https://build.frida.re/pool/main/r/re.frida.server/re.frida.server_17.22.0_iphoneos-arm64.deb
    ├─ ./var/jb/usr/sbin/frida-server
    └─ ./var/jb/usr/lib/frida-1.0/frida-agent.dylib
```

用 `ar` + `tar` 解出这两个文件即可（`.deb` = `ar` 归档，内含 `data.tar.xz`）。

> 为什么不能直接下 GitHub 的 `frida-server-<ver>-ios-arm64.xz`？—— 官方 release 里根本没有 iOS 的 server，只有 android / linux / macos / windows 以及 iOS 的 gadget / devkit。

### 4.2 把 `frida-server` 部署到设备 `/tmp`（不碰 `/var/jb`）

server 按「自身目录同级的 `lib`」去找 `frida-agent.dylib`，所以照 `sbin/` + `lib/` 同构摆放：

```bash
H=192.168.64.1
ssh root@$H 'mkdir -p /tmp/fxroot/usr/sbin /tmp/fxroot/usr/lib/frida-1.0'
scp frida-server      root@$H:/tmp/fxroot/usr/sbin/
scp frida-agent.dylib root@$H:/tmp/fxroot/usr/lib/frida-1.0/
ssh root@$H 'nohup /tmp/fxroot/usr/sbin/frida-server -l 0.0.0.0:27042 >/tmp/fxroot/frida.log 2>&1 &'
```

自检（主机侧）：

```bash
.venv/bin/python -c "import frida;d=frida.get_device_manager().add_remote_device('192.168.64.1:27042');print(len(d.enumerate_applications()))"
```

### 4.3 先把目标 App 整体拷到本机（只需一次）

```bash
ssh root@<IP> "cd /var/containers/Bundle/Application/<uuid> && tar cf - <App>.app" | tar xf -
```

用 `tar` 流式传，**设备端零落盘**。拷完可校验 sha256 是否一致。

### 4.4 砸壳 + 打包

```bash
tools/.venv/bin/python tools/frida-ios-dump/dump_local.py \
  -a ./ScannerPro.app \
  -o ./ScannerPro_8.27.2_砸壳.tipa \
  -F 192.168.64.1:27042 \
  -b com.readdle.Scanner
```

脚本会：暂存副本 → spawn/attach 目标 → 收内存字节 → 回填 → `cryptid=0` → 删 `SC_Info` → 打包 `.tipa`。

### 4.5 验证

```bash
unzip -o <产物>.tipa Payload/<App>.app/<App>
otool -l Payload/<App>.app/<App> | grep -A6 LC_ENCRYPTION   # cryptid 应为 0
```

原加密段现在应当**反汇编成连贯的 ARM64 代码**（而不是高熵乱码）。

### 4.6 收尾清理

```bash
ssh root@<IP> 'pkill frida-server; rm -rf /tmp/fxroot'
```

---

## 5. 两个适配脚本做了什么

### `dump_local.js`（agent）

- 枚举进程内路径含 `.app` 的模块（既含主程序，也含 App 内 Frameworks）；
- 解析每个 Mach-O 的 `LC_ENCRYPTION_INFO(_64)`，拿到 `cryptid / crypt_off / crypt_size`；
- 用 `NativePointer.readByteArray()` 把 `[crypt_off, crypt_off+crypt_size)` 读出来，`send()` 回传主机；
- **不在设备上写任何文件**（上游是写到 App 的 Documents 再 SCP，本项目改为 frida 直传）。

### `dump_local.py`（驱动）

1. 把**本机已有**的 `.app` 复制到 stage（不再从设备重拉）；
2. `add_remote_device()` 连网络 frida-server，`spawn`/attach 目标，`resume` 后稍等让内核完成解密；
3. 收到字节后，按设备路径映射到 stage 内文件，回填 `[crypt_off, …)`；
4. 遍历 stage：所有 Mach-O 的 `cryptid` 置 `0`，删除所有 `SC_Info`；
5. `zipfile` 打包为 `Payload/<App>.app/…` → `.tipa`。

---

## 6. 踩过的坑（重点）

1. **frida 17 删除了一批旧的全局 API**，上游 `dump.js` 是旧版 frida 写的，直接跑会 `TypeError: not a function`：
   - `Memory.readByteArray` / `Memory.readU32` → 改用 `NativePointer.readByteArray()` / `.readU32()`；
   - `Process.enumerateModulesSync` → 改用 `Process.enumerateModules()`；
   - `Module.findExportByName` → 改用 `Module.findGlobalExportByName`。
2. **iOS 版 frida-server 不在 GitHub release**，只在 `build.frida.re` 的 deb；且该 deb 是 rootless 布局，server 按「自身同级 lib」找 agent。想不落系统目录，就放 `/tmp/fxroot/{usr/sbin,usr/lib/frida-1.0}` 同构路径（本项目全程没碰 `/var/jb`）。
3. **不要重复拉整个 App**：本机已有逐字节一致的副本，只 dump「加密段」回填即可，既快又免在设备上留中间文件。
4. **扩展（appex）无法单独 dump**：`.appex` 不能作为独立进程 `spawn`（一启动就退，必须由系统宿主拉起）。因此扩展只能置 `cryptid=0`、**洞补不了** → 分享 / 小组件 / 快捷指令扩展可能崩。要补需在设备上**手动触发**对应扩展、attach 其宿主进程再 dump。
5. **`SC_Info` 要删**：它是 FairPlay 元数据，砸壳包里不应保留（对照样本同样没有）。`_CodeSignature` 可留——TrollStore 安装时会重新签名。
6. **时点**：`spawn` 后要 `resume` 并稍等，让内核把加密段解密到内存再读。

---

## 7. 复用到别的 App

换掉三个参数即可，`frida-server` 无需重装：

| 参数 | 含义 |
| --- | --- |
| `-a` | 本机 `.app` 目录 |
| `-b` | 目标 App 的 bundle id |
| `-o` | 输出 `.tipa` 文件名 |
| `-F` | frida-server 地址 `host:port` |

---

## 8. 已知限制

- **appex 扩展**：见坑 4（本项目未解决，需手动触发宿主）。
- 目前仅在 **Dopamine 无根 / iOS 16.3 / arm64e** 上验证。
