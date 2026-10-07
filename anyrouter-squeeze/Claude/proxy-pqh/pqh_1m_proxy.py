# -*- coding: utf-8 -*-
"""
PQH 中转站 —— 1m 上下文注入代理（由 anyrouter_1m_proxy.py 克隆而来）

用途
----
与 AnyRouter 版完全一致：Claude Desktop 3P(Gateway) 模式**无法自己注入**
`anthropic-beta` 请求头，本代理在本地做「透明转发 + 强制注入请求头」，
让桌面端能正常请求 PQH 的 Anthropic 兼容端点（`/v1/messages`）。

与 AnyRouter 版的差异
--------------------
- 上游换成 `pqh.ai`；
- 本地监听端口 **18123**（与 AnyRouter 版一致，便于复用同一份 Claude Desktop 配置；两者**互斥**，同时只能开一个）；
- 是否注入 1m 头可开关（`INJECT_BETA`）——若 PQH 不需要/不接受该 beta 头，置 False；
- 可选强制模型（`FORCE_MODEL`），例如 `claude-opus-5-5`。

运行
----
    pythonw pqh_1m_proxy.py      # 无窗口后台运行
    python  pqh_1m_proxy.py      # 前台运行（便于调试）

日志
----
    logs/proxy.log

验证
----
    netstat -ano | findstr 18123
"""
import http.server
import http.client
import json
import os
import time

# ============================ 配置 ============================
UPSTREAM_HOST = 'pqh.ai'          # PQH 中转站域名
UPSTREAM_PORT = 443
LISTEN_HOST = '127.0.0.1'
LISTEN_PORT = 18123               # 与 AnyRouter 版同端口：两者互斥，同时只能开一个

# 是否注入 1m 上下文头；PQH 若不需要/拒绝该头，请改成 False
INJECT_BETA = True
BETA_HEADER = 'context-1m-2025-08-07'

# 是否强制改写请求里的 model 字段（None = 透传客户端所发模型，不改写）
FORCE_MODEL = None                # 例：设为 'claude-opus-5-5' 强制走该模型
# =============================================================

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
LOG_DIR = os.path.join(BASE_DIR, 'logs')
LOG_FILE = os.path.join(LOG_DIR, 'proxy.log')


def log(msg):
    line = '[%s] %s' % (time.strftime('%Y-%m-%d %H:%M:%S'), msg)
    try:
        print(line, flush=True)  # pythonw 下无 stdout，忽略
    except Exception:
        pass
    try:
        os.makedirs(LOG_DIR, exist_ok=True)
        with open(LOG_FILE, 'a', encoding='utf-8') as f:
            f.write(line + '\n')
    except Exception:
        pass


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'

    def log_message(self, fmt, *args):
        pass  # 关闭默认访问日志，使用自定义日志

    def _forward(self, method):
        try:
            length = int(self.headers.get('Content-Length', 0) or 0)
            body = self.rfile.read(length) if length else None

            # 解析模型名用于日志；可选强制改写 model
            model_name = '?'
            if body and method == 'POST':
                try:
                    j = json.loads(body.decode('utf-8'))
                    model_name = j.get('model', '?')
                    if FORCE_MODEL and 'model' in j:
                        j['model'] = FORCE_MODEL
                        body = json.dumps(j, ensure_ascii=False).encode('utf-8')
                        model_name = FORCE_MODEL
                except Exception:
                    pass

            # 组装转发 headers
            fwd = {}
            skip = {'host', 'content-length', 'connection', 'transfer-encoding'}
            for k, v in self.headers.items():
                if k.lower() not in skip:
                    fwd[k] = v

            # 注入 1m beta header（若已有则合并）
            if INJECT_BETA and BETA_HEADER:
                existing = fwd.get('anthropic-beta')
                if existing:
                    fwd['anthropic-beta'] = existing + ',' + BETA_HEADER
                else:
                    fwd['anthropic-beta'] = BETA_HEADER

            log('>> %s %s model=%s' % (method, self.path, model_name))

            conn = http.client.HTTPSConnection(UPSTREAM_HOST, UPSTREAM_PORT, timeout=180)
            conn.request(method, self.path, body=body, headers=fwd)
            resp = conn.getresponse()

            # 转发响应头
            self.send_response(resp.status)
            for k, v in resp.getheaders():
                if k.lower() in ('connection', 'transfer-encoding', 'content-length'):
                    continue
                self.send_header(k, v)
            self.send_header('Transfer-Encoding', 'chunked')
            self.end_headers()

            log('<< %s model=%s status=%s' % (method, model_name, resp.status))

            # 流式转发 body（chunked）
            while True:
                chunk = resp.read(16384)
                if not chunk:
                    break
                self.wfile.write(('%x\r\n' % len(chunk)).encode('ascii'))
                self.wfile.write(chunk)
                self.wfile.write(b'\r\n')
                self.wfile.flush()
            self.wfile.write(b'0\r\n\r\n')
            self.wfile.flush()
            conn.close()
        except BrokenPipeError:
            pass
        except Exception as e:
            log('!! ERROR: %r' % e)
            try:
                self.send_error(502, 'proxy error: %r' % e)
            except Exception:
                pass

    def do_POST(self):
        self._forward('POST')

    def do_GET(self):
        self._forward('GET')

    def do_OPTIONS(self):
        self.send_response(204)
        self.send_header('Allow', 'GET, POST, OPTIONS')
        self.end_headers()


if __name__ == '__main__':
    try:
        server = http.server.ThreadingHTTPServer((LISTEN_HOST, LISTEN_PORT), Handler)
    except OSError as e:
        # 端口被占用：说明已有实例在运行，直接退出
        log('!! Port %d already in use (%r), another instance running? exit.' % (LISTEN_PORT, e))
        raise SystemExit(0)
    log('PQH 1m proxy listening on http://%s:%d -> https://%s (inject_beta=%s: %s, force_model=%s)'
        % (LISTEN_HOST, LISTEN_PORT, UPSTREAM_HOST, INJECT_BETA, BETA_HEADER, FORCE_MODEL))
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.shutdown()
