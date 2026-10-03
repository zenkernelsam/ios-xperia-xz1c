# -*- coding: utf-8 -*-
"""
AnyRouter(及其他 Anthropic 兼容中转站) 1m 上下文注入代理

用途：
    Claude Desktop 3P 模式接中转站时，若中转站强制要求请求携带
    anthropic-beta: context-1m-2025-08-07 请求头（否则返回 400
    "1m 上下文已经全量可用，请启用 1m 上下文后重试"），而 Claude
    Desktop 又不支持配置该头（inferenceGatewayHeaders 对 Code 模式
    无效），可将本代理作为中转：把 3P profile 的
    inferenceGatewayBaseUrl 指向本代理，由代理统一注入请求头。

运行：
    pythonw anyrouter_1m_proxy.py      # 无窗口后台运行
    python  anyrouter_1m_proxy.py      # 前台运行（便于调试）

日志：
    logs/proxy.log

自定义：
    换中转站时修改 UPSTREAM_HOST / UPSTREAM_PORT；
    换端口时修改 LISTEN_PORT，并同步修改 3P profile 的
    inferenceGatewayBaseUrl。
"""
import http.server
import http.client
import json
import os
import time

UPSTREAM_HOST = 'anyrouter.top'
UPSTREAM_PORT = 443
BETA_HEADER = 'context-1m-2025-08-07'
LISTEN_HOST = '127.0.0.1'
LISTEN_PORT = 18123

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

            # 解析模型名用于日志
            model_name = '?'
            if body and method == 'POST':
                try:
                    j = json.loads(body.decode('utf-8'))
                    model_name = j.get('model', '?')
                except Exception:
                    pass

            # 组装转发 headers
            fwd = {}
            skip = {'host', 'content-length', 'connection', 'transfer-encoding'}
            for k, v in self.headers.items():
                if k.lower() not in skip:
                    fwd[k] = v

            # 注入 1m beta header（若已有则合并）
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
    log('1m proxy listening on http://%s:%d -> https://%s (inject anthropic-beta: %s)'
        % (LISTEN_HOST, LISTEN_PORT, UPSTREAM_HOST, BETA_HEADER))
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        server.shutdown()
