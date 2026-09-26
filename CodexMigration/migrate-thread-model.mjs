// 把 Codex 会话的模型换掉，并同步 rollout / 全局状态三处。
// 用法: node migrate-thread-model.mjs <会话id前缀|ALL> <新模型> [新档位]
// 注意: 运行前必须完全退出 Codex，否则会被写回。
//
// 背景: Codex 的会话级模型同时存在于
//   1) ~/.codex/state_5.sqlite 的 threads.model / threads.reasoning_effort （权威值）
//   2) ~/.codex/sessions/<年>/<月>/<日>/rollout-*.jsonl 里的 "model":"<名字>"
//   3) ~/.codex/.codex-global-state.json 里的 "model":"<名字>"（UI 当前模型）
// 只改一处会被另外两处"修正"回去。
import fs from 'node:fs';
import path from 'node:path';
import { DatabaseSync } from 'node:sqlite';

const home = process.env.USERPROFILE;
const codexDir = path.join(home, '.codex');
const dbPath = path.join(codexDir, 'state_5.sqlite');
const sessionsDir = path.join(codexDir, 'sessions');
const globalState = path.join(codexDir, '.codex-global-state.json');

const [needle, newModel, newEffortRaw] = process.argv.slice(2);
if (!needle || !newModel) {
  console.error('用法: node migrate-thread-model.mjs <会话id前缀|ALL> <新模型> [新档位]');
  process.exit(1);
}
const newEffort = newEffortRaw || 'max';
const stamp = new Date().toISOString().replace(/[:.]/g, '-');
const log = (...a) => console.log(...a);

// ---------- 0) 安全检查：Codex 必须已退出 ----------
try {
  const { execSync } = await import('node:child_process');
  const out = execSync('powershell -NoProfile -Command "Get-Process -Name codex -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id"').toString().trim();
  if (out) {
    console.error(`!! Codex 仍在运行 (pid: ${out.replace(/\s+/g, ' ')})，请完全退出后再执行`);
    process.exit(1);
  }
  log('Codex 已退出 OK');
} catch { /* 检查失败不阻断 */ }

// ---------- 1) 备份数据库 ----------
const backupDir = path.join(codexDir, 'sqlite-backup-' + stamp);
fs.mkdirSync(backupDir, { recursive: true });
for (const f of ['state_5.sqlite', 'state_5.sqlite-wal', 'state_5.sqlite-shm']) {
  const p = path.join(codexDir, f);
  if (fs.existsSync(p)) fs.copyFileSync(p, path.join(backupDir, f));
}
log('数据库备份:', backupDir);

// ---------- 2) 选目标 + 改数据库 ----------
const db = new DatabaseSync(dbPath);
const where = needle === 'ALL' ? 'archived = 0 AND model <> ?' : 'archived = 0 AND id LIKE ?';
const arg = needle === 'ALL' ? newModel : needle + '%';
const rows = db.prepare(`SELECT id, model, reasoning_effort, title FROM threads WHERE ${where}`).all(arg);
if (!rows.length) {
  log('没有需要改的会话');
  db.close();
  process.exit(0);
}

const upd = db.prepare('UPDATE threads SET model = ?, reasoning_effort = ? WHERE id = ?');
for (const r of rows) {
  upd.run(newModel, newEffort, r.id);
  log(`  DB  ${r.id.slice(0, 13)}  ${r.model}/${r.reasoning_effort} -> ${newModel}/${newEffort}   ${String(r.title || '').slice(0, 24)}`);
}
db.close();

// ---------- 3) 改 rollout（只替换 JSON 的 model 字段） ----------
const oldModels = [...new Set(rows.map((r) => r.model))];
let touched = 0;
let replaced = 0;

function handleRollout(p) {
  const name = path.basename(p);
  if (!rows.some((r) => name.includes(r.id))) return; // 只动目标会话的记录
  const original = fs.readFileSync(p, 'utf8');
  let s = original;
  let n = 0;
  for (const om of oldModels) {
    const pat = `"model":"${om}"`;
    const c = s.split(pat).length - 1;
    if (c) {
      s = s.split(pat).join(`"model":"${newModel}"`);
      n += c;
    }
  }
  if (!n) return;
  fs.writeFileSync(p + '.bak-' + stamp, original); // 原始内容备份
  fs.writeFileSync(p, s, 'utf8');
  touched++;
  replaced += n;
  log(`  rollout ${name.slice(0, 52)}... 替换 ${n} 处`);
}

function walk(dir) {
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    const p = path.join(dir, e.name);
    if (e.isDirectory()) walk(p);
    else if (e.name.endsWith('.jsonl')) handleRollout(p);
  }
}
if (fs.existsSync(sessionsDir)) walk(sessionsDir);

// ---------- 4) 全局状态里的同名字段（仅单个会话模式；谨慎） ----------
if (needle !== 'ALL' && fs.existsSync(globalState)) {
  const s = fs.readFileSync(globalState, 'utf8');
  for (const om of oldModels) {
    const pat = `"model":"${om}"`;
    if (s.includes(pat)) {
      const bak = globalState + '.bak-' + stamp;
      fs.writeFileSync(bak, s, 'utf8');
      fs.writeFileSync(globalState, s.split(pat).join(`"model":"${newModel}"`), 'utf8');
      log(`  全局状态: "${om}" -> "${newModel}"（备份 ${path.basename(bak)}）`);
      break;
    }
  }
}

log('');
log(`完成：数据库 ${rows.length} 个会话；rollout ${touched} 个文件、${replaced} 处字段。`);
log('下一步：打开 Codex，到网关日志确认出现 -> selector=' + newModel);
