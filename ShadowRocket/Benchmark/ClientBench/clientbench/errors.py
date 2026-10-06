"""Error taxonomy — stable error_class strings used across cells/failures."""

# --- subscription / parse ---
FETCH_HTTP_ERROR = "fetch_http_error"
FETCH_TIMEOUT = "fetch_timeout"
FETCH_TOO_LARGE = "fetch_too_large"
FETCH_FAILED = "fetch_failed"
DECODE_FAILED = "decode_failed"
PARSE_ERROR = "parse_error"

# --- capability ---
UNSUPPORTED_PROTOCOL = "unsupported_protocol"
UNSUPPORTED_BY_CORE = "unsupported_by_core"
ADAPTER_LIMITATION = "adapter_limitation"

# --- process / config ---
CONFIG_INVALID = "config_invalid"
SPAWN_FAILED = "spawn_failed"
PORT_CONFLICT = "port_conflict"
CORE_EXITED_EARLY = "core_exited_early"
CORE_HUNG = "core_hung"
CORE_UNLAUNCHABLE = "core_unlaunchable"   # loader/runtime failure (e.g. 0xC0000135)

# --- socks5 ---
SOCKS_NOT_LISTENING = "socks_not_listening"
SOCKS_GREETING_FAILED = "socks_greeting_failed"
SOCKS_AUTH_FAILED = "socks_auth_failed"
SOCKS_NO_ACCEPTABLE_METHOD = "socks_no_acceptable_method"
SOCKS_REPLY_ERROR = "socks_reply_error"      # + reply code in detail
CONNECT_REFUSED = "connect_refused"
CONNECT_TIMEOUT = "connect_timeout"
CONNECT_FAILED = "connect_failed"

# --- l1 http ---
TLS_FAILED = "tls_failed"
HTTP_ERROR = "http_error"
HTTP_BAD_STATUS = "http_bad_status"
BODY_MISMATCH = "body_mismatch"
RESPONSE_TRUNCATED = "response_truncated"
TIMEOUT = "timeout"

# --- l2 dns ---
DNS_NOT_A_RESPONSE = "dns_not_a_response"   # QR bit clear — echoed query
DNS_BAD_RCODE = "dns_bad_rcode"             # response rcode != expected
DNS_NO_ANSWERS = "dns_no_answers"           # NOERROR but empty answer
DNS_NXDOMAIN_OR_FAIL = "dns_nxdomain_or_fail"
DNS_UNEXPECTED = "dns_unexpected"           # e.g. drop.* answered

# --- l4 speedtest ---
PROXY_NOT_CONFIRMED = "proxy_not_confirmed"   # ok run but 0 endpoint hits
PROXY_FLAG_BYPASSED = "proxy_flag_bypassed"   # dead-proxy control got hits
SPEEDTEST_FAILED = "speedtest_failed"

# --- l5 throughput ---
BAD_DIRECTION = "bad_direction"

# --- l6 udp ---
UDP_LOSS = "udp_loss"
UNAVAILABLE_ENDPOINT = "unavailable_endpoint"  # fixture can't provide it

# --- l7 soak ---
SOAK_ERRORS = "soak_errors"

# --- teardown / measurement ---
TEARDOWN_INCOMPLETE = "teardown_incomplete"
ORPHAN_PROCESSES = "orphan_processes"
MEASUREMENT_LIMITED = "measurement_limited"

# --- statuses (the `status` column) ---
PASS = "pass"
FAIL = "fail"
STATUS_TIMEOUT = "timeout"
UNSUPPORTED = "unsupported"
NOT_PROXY_CONFIRMED = "not_proxy_confirmed"
UNAVAILABLE = "unavailable"               # core present but cannot launch

SOCKS_REPLY_NAMES = {
    0x00: "succeeded",
    0x01: "general_failure",
    0x02: "not_allowed",
    0x03: "network_unreachable",
    0x04: "host_unreachable",
    0x05: "connection_refused",
    0x06: "ttl_expired",
    0x07: "command_not_supported",
    0x08: "address_type_not_supported",
}
