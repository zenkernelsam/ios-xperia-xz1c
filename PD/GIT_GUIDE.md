# Git 提交指引（GUI 开发 AI 必读）
# =============================================
# 本文件解决一个历史痛点: cmd.exe 是 GBK 编码, 直接用 git commit -m 写中文/多行
# 消息会产生乱码提交历史。项目已有防乱码脚本, 照着做就不会再犯。

---

## 一、仓库结构（先搞清你在哪个仓库）

```
D:\Desktop\Patch\          ← git 仓库根 (只有一个仓库!)
├── .git/
├── PD\                    ← 项目主目录 (文档/脚本/winform 全在这)
│   ├── GUI\winform\       ← ★ C# WinForms 项目 (你写代码的地方)
│   ├── git_commit.py      ← ★ 防乱码提交脚本
│   ├── fix_commit_msgs.py ← 乱码修复脚本(备用)
│   └── ... 其他文档脚本
```

**关键**: 整个 `Patch` 是一个仓库。你在 `GUI\winform` 写的代码，
在仓库根 `D:\Desktop\Patch` 或 `D:\Desktop\Patch\PD` 任意位置提交都行。

---

## 二、黄金规则（三条, 违反会乱码）

1. **永远用 `git_commit.py` 提交, 不要直接敲 `git commit -m`**（cmd 会乱码）
2. commit message **推荐纯英文 ASCII**（中文虽然 Python 传参不乱码,
   但英文最保险, 而且 GitHub 上跨平台显示统一）
3. **绝不 force push**。push 被拒就 `pull --rebase` 再 push

---

## 三、标准提交流程（照着敲）

```powershell
# 在 PD 目录(或仓库任意位置):
cd D:\Desktop\Patch\PD
python git_commit.py "feat: add ring gauge control with 45W guard thread" --push
```

脚本做了什么：
1. `git add -A`（添加所有变更）
2. `git commit -m "<你的消息>"`（Python subprocess 传参, 防 GBK 乱码）
3. `--push` 可选, 加上就顺便 `push --force-with-lease`

**消息格式建议**（模仿已有历史）：
```
feat: xxx      → 新功能
fix: xxx       → 修 bug
docs: xxx      → 文档
chore: xxx     → 杂项(路径修正/清理)
refactor: xxx  → 重构
```

---

## 四、git_commit.py 的两个注意点

1. **GIT 路径**: 脚本内硬编码了 GitHub Desktop 的 git:
   `C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe`
   - 如果 GitHub Desktop 更新了, 这个路径会失效 → 报错说找不到 git
   - 处理: 改用 VS 2022 的 git（见下节），或更新脚本里的 GIT 路径
2. **TOP 路径**: `TOP = r"D:\Desktop\Patch"` 指向仓库根。
   如果项目又搬家了, 改这里。

---

## 五、手动 git 兜底（不用脚本时）

```powershell
# VS 2022 自带 git 的完整路径:
$git = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\TeamFoundation\Team Explorer\Git\cmd\git.exe"

& $git status
& $git add -A
& $git commit -m "ASCII only message, NO Chinese here"
& $git push origin main
```

**手动提交时 message 必须纯 ASCII**, 否则 cmd 的 GBK 编码会把中文变成乱码。
这就是为什么优先用 git_commit.py。

---

## 六、push 被拒（stale info / rejected）怎么办

```powershell
# 场景: 远端有新 commit, 你 push 被拒
cd D:\Desktop\Patch
& $git pull --rebase origin main
& $git push origin main
```

**不要** `push -f`。这是共享仓库, force push 会抹掉别人的提交。

---

## 七、已经乱码了怎么办

历史 commit message 乱码（如 `feat(PD): Windows 45W鍔熺巼...`）：
```powershell
cd D:\Desktop\Patch\PD
python fix_commit_msgs.py   # 修一批历史消息
```
或者只修最近一个用 `fix_commit_encoding.py`。

**实际上**: 历史乱码不影响功能, 不修也行。重点是**新提交别再乱码**。

---

## 八、GUI/winform 项目专属注意

1. **bin/ 和 obj/ 已被 .gitignore 排除**（`GUI\winform\.gitignore`）。
   编译产物不要 add 进去。
2. `winform.csproj.user` 也被忽略（VS 用户本地配置）。
3. 每次提交前跑一次 `dotnet build` 确认能编译, 再 commit。
4. 你的提交会出现在仓库根, GitHub Desktop 能看到完整 diff。

---

## 九、GitHub Desktop 的定位

- **用户（人）**用它看图、看 diff、看历史
- **你（AI）**用命令行 git_commit.py 提交
- 两者操作同一仓库, 互不冲突。你 push 后, 用户的 GitHub Desktop
  刷新(Fetch)就能看到你的提交。
- 如果用户在 GitHub Desktop 里也改了东西并 push 了, 你 push 被拒 →
  按第六节 pull --rebase。

---

## 十、快速自检清单（每次提交前 30 秒）

- [ ] `dotnet build` 通过?（winform 项目）
- [ ] commit message 是英文/简短?
- [ ] 用的 git_commit.py 而非裸 git commit?
- [ ] push 被拒时没冲动 force push?

全绿 → 提交。有问题 → 看对应章节。
