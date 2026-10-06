# ShadowCore 架构（与规格书对应）

本内核按 `analysis/PORT_SPEC.md` 的分层自研，目标逻辑等价。

> 本文描述 **v0.1 Go 原型**的分层（历史记录）。该原型源码已于 R084 退役删除
> （与 `ShadowCore-Legacy` 逐字节同源，Legacy 副本可对照）；当前实现为 Rust
> `core/`，同分层概念落在 `core/src/`（`inbound/`、`backend/`、`config.rs`、
> `socks.rs` 等）。

## 分层（v0.1 Go 原型，历史）
```
cmd/shadowcore        入口：加载 config，起 inbound
internal/config       Server/Inbound 模型（对应 DLWServer 子集）
internal/inbound      SOCKS5 CONNECT / HTTP CONNECT（mixed 嗅探）
internal/backend      后端契约 + 注册表 + direct/SS/Trojan
internal/socks        ATYP 地址编码（SS/Trojan 共用）
```

## 数据流（一条连接）
```
client --SOCKS5/HTTP--> inbound handler --> target("host:port")
   --> backend.Dial(target)  --> 出站 net.Conn
   --> 双向 io.Copy（pipe）
```

## 后端契约（对应 DLWBackend）
```go
type Backend interface { Name() string; Dial(target string) (net.Conn, error) }
```
- 注册表 `Register(type, factory)` ≈ `+[DLWBackend initialize]` 的 type→class 字典。
- SS/Trojan 各自实现 `Dial`，内部完成"连接+握手+首帧"，返回可读写流。

## Shadowsocks AEAD（对应 DLWSSBackend）
- 主密钥：`EVP_BytesToKey(MD5, password)`；子密钥：`HKDF-SHA1(master, salt, "ss-subkey")`。
- 帧：`[salt][enc(len 2B)+tag16][enc(payload)+tag16]`，nonce 为 12B 小端计数器，逐帧自增。
- 支持 aes-128-gcm / aes-256-gcm（stdlib）。

## Trojan（对应 DLWTrojanBackend）
- 请求：`hex(SHA224(password)) + CRLF + CMD + ATYP+addr+port + CRLF + payload`；CMD 0x01=CONNECT。
- 传输：TLS（学习版 `InsecureSkipVerify=true`）。

## 后续（M3+）
UDP ASSOCIATE、DNS/Fake-IP、规则索引、Lua 桥、更多协议——见 `../analysis/PORT_SPEC.md` §2~§6 与 `PORT_CHECKLIST.md`。
