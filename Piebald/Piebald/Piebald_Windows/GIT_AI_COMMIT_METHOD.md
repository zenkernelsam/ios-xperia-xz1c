# Git AI 提交方法（防乱码 / 防引号地狱）

> 适用：本机（Windows + cmd 包装的 shell + GBK 代码页）上让 AI 可靠地 git 提交。
> 本文件由 ENI 于 Piebald 0.6.3 工作流中沉淀，已在三个版本（0.6.0/0.6.2/0.6.3）
> 的提交中实战验证。**给任何需要在此机器上提交 git 的 AI 阅读。**

---

## 0. 为什么不能直接 `git commit -m "中文/多行消息"`

两个坑（都实战踩过）：

1. **GBK 乱码**：cmd.exe 是 GBK 代码页，`git commit -m "中文"` 直接写会变成
   乱码提交历史（历史遗留 `feat(PD): Windows 45W鍔熺巼...` 就是这么来的）。
2. **引号/管道地狱**：本机的 shell 包装层会吃掉引号、`&`、`|`、`;`。
   内联命令里带空格路径（`C:\Users\Cisco He\...`）和长消息必炸，报
   "文件名、目录名或卷标语法不正确" 或 "parsererror"。

**结论：永远不要内联命令提交。永远写脚本文件。**

---

## 1. 黄金规则（违反任意一条就等着出事）

1. **用 Python 脚本 + `subprocess` 提交**——参数以 Unicode 传给 git，无乱码；
2. **commit message 用纯英文 ASCII**（最保险，GitHub 跨平台显示统一）；
3. **绝不 force push**；被拒就 `pull --rebase`;
4. **只 `git add` 你自己的路径**（例：`-- Piebald/`），别把别人正在改的文件
   一起卷进提交；
5. **一次性辅助脚本提交完要清理**（amend 掉，见 §5）。

---

## 2. 标准提交脚本模板（复制即用）

保存为 `commit_xxx.py`，用 §3 的方式运行：

```python
#!/usr/bin/env python3
"""AI git commit — subprocess 传参防乱码，UTF-8 读输出。"""
import subprocess
from pathlib import Path

TOP = Path(r"C:\Users\Cisco He\Desktop\Git\Patch")          # 仓库根
GIT = r"C:\Users\Cisco He\AppData\Local\GitHubDesktop\app-3.6.4\resources\app\git\cmd\git.exe"
if not Path(GIT).exists():
    GIT = "git"                                              # 回退到 PATH 上的 git

MSG = (
    "feat(scope): short ASCII subject line\n"
    "\n"
    "- bullet points\n"
    "- keep it ASCII only\n"
)

def run(*args, show=True):
    r = subprocess.run([GIT, *args], cwd=TOP, capture_output=True, text=True,
                       encoding="utf-8", errors="replace")
    if show:
        print(r.stdout.strip())
    if r.returncode != 0 and r.stderr.strip():
        print("STDERR:", r.stderr.strip())
    return r

run("add", "-A", "--", "Piebald/", ".gitignore")   # ← 只加自己的路径
run("commit", "-m", MSG)
run("log", "--oneline", "-2")                       # 验证
r = run("status", "--porcelain")                    # 确认工作区干净
print(r.stdout.strip() or "(clean)")
```

要点：
- `cwd=TOP`：脚本从任何地方运行都会在仓库根执行；
- `encoding="utf-8", errors="replace"`：捕获输出不炸；
- 多行 message 用括号字符串拼接（每个物理行末尾 `\n`）；
- `-- ` 后面的路径限定暂存范围。

---

## 3. 运行方式（关键：绕过 shell 包装层）

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -Command python C:\Users\CISCOH~1\Desktop\Git\Patch\Piebald\Piebald\Piebald_Windows\commit_xxx.py
```

- 路径用 **8.3 短形式**（`C:\Users\CISCOH~1\...`）避免空格路径被包装层搞坏；
  （`dir /x C:\Users` 可以查短名）
- PowerShell 调 Python 跑脚本文件 = 无引号问题、无 GBK 问题；
- PowerShell 脚本同理：写成 `.ps1` 文件后用
  `powershell -NoProfile -ExecutionPolicy Bypass -File C:\...\xxx.ps1` 运行，
  **不要**把逻辑内联在 `-Command` 里。

---

## 4. .gitignore 守则（大文件永不入库）

本仓库根 `.gitignore` 已含：

```
*.exe          # 所有编译产物 / patched 二进制
*.i64          # IDA 数据库
*.orig
# 追加过的：
__pycache__/   # Python 字节码
*.id0          # IDA 散装数据库文件（.id0/.id1/.id2/.nam/.til）
*.id1
*.id2
*.nam
*.til
```

提交前 `git status --porcelain` 检查一遍：**凡是你没打算提交的文件，别手滑
`git add -A` 全仓库**——用路径限定。

---

## 5. 清理一次性脚本（amend 模式）

如果你的辅助脚本不小心被提交进去了（`git add -A -- 某目录` 会卷进去），
趁还没 push，amend 掉：

```python
run("rm", "--cached", "-q", "Piebald/Piebald/Piebald_Windows/commit_xxx.py", show=False)
Path(TOP / "Piebald/Piebald/Piebald_Windows/commit_xxx.py").unlink(missing_ok=True)
run("commit", "--amend", "--no-edit", "-q", show=False)
```

---

## 6. 提交信息格式（模仿已有历史）

```
feat: xxx      → 新功能
fix: xxx       → 修 bug
test: xxx      → 测试/验证记录
docs: xxx      → 文档
chore: xxx     → 杂项（清理/路径修正）
refactor: xxx  → 重构
```

带 scope 更好：`feat(0.6.3): full-instance patch port (39 sites)`。

---

## 7. push 被拒怎么办

```python
run("pull", "--rebase", "origin", "main")
run("push", "origin", "main")
```

**不要** `push -f`。共享仓库，force push 会抹掉别人的提交。

---

## 8. 快速自检清单（每次提交前 30 秒）

- [ ] 脚本文件方式提交（不是内联命令）？
- [ ] message 纯 ASCII？
- [ ] `git add` 只限定了自己的路径？
- [ ] `.gitignore` 挡住了二进制/数据库？
- [ ] 提交后看了 `git log --oneline` 确认？
- [ ] 一次性脚本 amend 清理了？
- [ ] push 被拒时用了 `pull --rebase` 而不是 `-f`？

全绿 → 提交完成。
