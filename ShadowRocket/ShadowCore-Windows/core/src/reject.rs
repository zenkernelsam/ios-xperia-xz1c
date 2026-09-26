//! `-[DLWScriptStream rejectDataWithResult:]` — the canned HTTP responses a
//! REJECT decision writes back to the client, ported from the binary at
//! 0x1000bd0dc / 0x1000bcd2c / 0x1000bd2f4 with the payload blobs lifted out
//! of the IDB (`unk_1007E75C0` GIF, `unk_1007E75D0` mp4, `unk_10071AA58`
//! content-type table, `off_10071AAA8`/`off_10071AAE0` day/month names).

use std::time::{SystemTime, UNIX_EPOCH};

/// `unk_10071AA58` — `{len, ptr}` pairs, indexed by the `contentType:` arg.
const CONTENT_TYPES: [&str; 5] = [
    "text/html; charset=UTF-8",
    "application/json",
    "image/gif",
    "text/plain",
    "video/mp4",
];

const DAYS: [&str; 7] = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"];
const MONTHS: [&str; 12] = [
    "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
];

/// `unk_1007E75C0` — 43-byte GIF89a 1x1 (`rejectGIFData` body).
const GIF_1PX: &[u8] = &[
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x01, 0x00, 0x01, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0x21, 0xf9, 0x04, 0x01, 0x00, 0x01, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x4c, 0x01, 0x00, 0x3b,
];

/// `unk_1007E75D0` — 665-byte empty isom/mp41 `ftyp`+`mdat`+`moov`
/// (`rejectVideoData` body).
const MP4_EMPTY: &[u8] = &[
    0x00, 0x00, 0x00, 0x18, 0x66, 0x74, 0x79, 0x70, 0x69, 0x73, 0x6f, 0x6d, 0x00, 0x00, 0x00, 0x00,
    0x69, 0x73, 0x6f, 0x6d, 0x6d, 0x70, 0x34, 0x31, 0x00, 0x00, 0x00, 0x08, 0x66, 0x72, 0x65, 0x65,
    0x00, 0x00, 0x00, 0x26, 0x6d, 0x64, 0x61, 0x74, 0x21, 0x0b, 0x50, 0x28, 0x7d, 0xc0, 0x14, 0x3e,
    0xe1, 0xc0, 0x21, 0x0b, 0x50, 0x00, 0x7d, 0xc0, 0x00, 0x3e, 0xe1, 0xc0, 0x21, 0x0b, 0x50, 0x00,
    0x7d, 0xc0, 0x00, 0x3e, 0xe1, 0xc0, 0x00, 0x00, 0x02, 0x53, 0x6d, 0x6f, 0x6f, 0x76, 0x00, 0x00,
    0x00, 0x6c, 0x6d, 0x76, 0x68, 0x64, 0x00, 0x00, 0x00, 0x00, 0xc7, 0x31, 0x47, 0x77, 0xc7, 0x31,
    0x47, 0x77, 0x00, 0x01, 0x5f, 0x90, 0x00, 0x00, 0x18, 0x7d, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00,
    0x01, 0xb6, 0x69, 0x6f, 0x64, 0x73, 0x00, 0x00, 0x00, 0x10, 0x0d, 0x00, 0x4f, 0xff, 0xff, 0xff,
    0x15, 0xff, 0x0e, 0x04, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x01, 0xc4, 0x74, 0x72, 0x61, 0x6b,
    0x00, 0x00, 0x00, 0x5c, 0x74, 0x6b, 0x68, 0x64, 0x00, 0x00, 0x00, 0x07, 0xc7, 0x31, 0x47, 0x77,
    0xc7, 0x31, 0x47, 0x77, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x7d,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x16, 0x0d, 0x6d, 0x64, 0x69, 0x61, 0x00, 0x00, 0x00, 0x20, 0x6d,
    0x64, 0x68, 0x64, 0x00, 0x00, 0x00, 0x00, 0xc7, 0x31, 0x47, 0x77, 0xc7, 0x31, 0x47, 0x77, 0x00,
    0x00, 0xac, 0x44, 0x00, 0x00, 0x0b, 0xff, 0x15, 0xc7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x34, 0x68,
    0x64, 0x6c, 0x72, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x73, 0x6f, 0x75, 0x6e, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x53, 0x6f, 0x75, 0x6e, 0x64, 0x20,
    0x4d, 0x65, 0x64, 0x69, 0x61, 0x20, 0x48, 0x61, 0x6e, 0x64, 0x6c, 0x65, 0x72, 0x00, 0x00, 0x00,
    0x01, 0x04, 0x6d, 0x69, 0x6e, 0x66, 0x00, 0x00, 0x00, 0x10, 0x73, 0x6d, 0x68, 0x64, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x64, 0x69, 0x6e, 0x66, 0x00, 0x00, 0x00, 0x1c, 0x64,
    0x72, 0x65, 0x66, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c, 0x75,
    0x72, 0x6c, 0x20, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xc8, 0x73, 0x74, 0x62, 0x6c, 0x00,
    0x00, 0x00, 0x64, 0x73, 0x74, 0x73, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
    0x00, 0x00, 0x54, 0x6d, 0x70, 0x34, 0x61, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x10, 0x00, 0x00,
    0x00, 0x00, 0xac, 0x44, 0x00, 0x00, 0x00, 0x00, 0x30, 0x65, 0x73, 0x64, 0x73, 0x00, 0x00, 0x00,
    0x00, 0x03, 0x80, 0x80, 0x80, 0x1f, 0x00, 0x40, 0x10, 0x04, 0x80, 0x80, 0x80, 0x14, 0x40, 0x15,
    0x00, 0x06, 0x00, 0x00, 0x00, 0x0d, 0x75, 0x00, 0x00, 0x0d, 0x75, 0x05, 0x80, 0x80, 0x80, 0x02,
    0x12, 0x10, 0x06, 0x01, 0x02, 0x00, 0x00, 0x00, 0x18, 0x73, 0x74, 0x74, 0x73, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00,
    0x1c, 0x73, 0x74, 0x73, 0x63, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x14, 0x73, 0x74, 0x73,
    0x7a, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
    0x14, 0x73, 0x74, 0x63, 0x6f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x28,
];

/// `httpResponseWithCode:contentType:body:contentLength:` — the verbatim
/// wire layout: `HTTP/1.1 <status>\r\nContent-Length: <n>\r\nContent-Type:
/// <mime>\r\nDate: <RFC1123 GMT>\r\nConnection: close\r\n\r\n` + body.
/// Status text: 404 → "404 Not Found", 405 → "405 Not Allowed", any other
/// code → "200 OK" (the binary's table has exactly three entries).
fn http_response(code: u32, ct: usize, body: &[u8]) -> Vec<u8> {
    let status = if code == 404 {
        "404 Not Found"
    } else if code == 405 {
        "405 Not Allowed"
    } else {
        "200 OK"
    };
    // `gmtime` of the wall clock — civil-from-days, no tz lookups.
    let secs = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0);
    let days = secs / 86400;
    let tod = secs % 86400;
    let (y, m, d) = civil_from_days(days as i64);
    let wday = ((days as i64 % 7) + 4).rem_euclid(7) as usize; // 1970-01-01 = Thu
    let mut out = Vec::with_capacity(128 + body.len());
    out.extend_from_slice(b"HTTP/1.1 ");
    out.extend_from_slice(status.as_bytes());
    out.extend_from_slice(format!("\r\nContent-Length: {}", body.len()).as_bytes());
    out.extend_from_slice(b"\r\nContent-Type: ");
    out.extend_from_slice(CONTENT_TYPES[ct.min(CONTENT_TYPES.len() - 1)].as_bytes());
    out.extend_from_slice(
        format!(
            "\r\nDate: {}, {:02} {} {} {:02}:{:02}:{:02} GMT",
            DAYS[wday],
            d,
            MONTHS[(m - 1) as usize],
            y,
            tod / 3600,
            (tod % 3600) / 60,
            tod % 60
        )
        .as_bytes(),
    );
    out.extend_from_slice(b"\r\nConnection: close\r\n\r\n");
    out.extend_from_slice(body);
    out
}

/// Howard Hinnant's `civil_from_days` — `days` is days since 1970-01-01.
fn civil_from_days(z: i64) -> (i64, i64, i64) {
    let z = z + 719468;
    let era = if z >= 0 { z } else { z - 146096 } / 146097;
    let doe = z - era * 146097;
    let yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    let y = yoe + era * 400;
    let doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    let mp = (5 * doy + 2) / 153;
    let d = doy - (153 * mp + 2) / 5 + 1;
    let m = if mp < 10 { mp + 3 } else { mp - 9 };
    (if m <= 2 { y + 1 } else { y }, m, d)
}

/// The six producers — each is `httpResponseWithCode:` with the
/// binary's constant arguments.
fn reject_200() -> Vec<u8> {
    http_response(200, 3, &[])
}
fn reject_gif() -> Vec<u8> {
    http_response(200, 2, GIF_1PX)
}
fn reject_dict() -> Vec<u8> {
    http_response(200, 1, b"{}")
}
fn reject_array() -> Vec<u8> {
    http_response(200, 1, b"[]")
}
fn reject_video() -> Vec<u8> {
    http_response(200, 4, MP4_EMPTY)
}
fn reject_none() -> Vec<u8> {
    http_response(404, 0, &[])
}

/// `-[DLWScriptStream rejectDataWithName:]` — each length/suffix arm is
/// an exact string equality (the C's overlapped 8-byte prefix reads).
/// `None` = the caller ORs flag 0x4000 and keeps reading: REJECT-DROP's
/// silent swallow.
fn reject_data_with_name(name: &str, plain_http: bool) -> Option<Vec<u8>> {
    if name == "REJECT-DROP" {
        return None;
    }
    if !plain_http {
        return Some(reject_none());
    }
    Some(match name {
        "REJECT-200" => reject_200(),
        "REJECT-IMG" | "REJECT-TINY-GIF" => reject_gif(),
        "REJECT-DICT" => reject_dict(),
        "REJECT-ARRAY" => reject_array(),
        "REJECT-VIDEO" => reject_video(),
        _ => reject_none(),
    })
}

/// `-[DLWTcpStream redirect:]` — the url-rewrite redirect's canned
/// response: 302 for GET/HEAD (llhttp methods 1/2 — `isRedirect`'s
/// method-preserving split), 307 for everything else; a one-space body
/// (`Content-Length: 1`) so the connection can close.
pub fn redirect_response(url: &str, method_get_or_head: bool) -> Vec<u8> {
    let status = if method_get_or_head {
        "302 Found"
    } else {
        "307 Temporary Redirect"
    };
    format!(
        "HTTP/1.1 {status}\r\nContent-Type: text/html\r\nLocation: {url}\r\nContent-Length: 1\r\nProxy-Connection: close\r\nConnection: close\r\n\r\n "
    )
    .into_bytes()
}

/// `-[DLWScriptStream rejectDataWithResult:]` — a named result dispatches
/// on the string table; a nameless one on `v11 = (value>>8) & mask` where
/// the mask widens 15→63 under value bit 0x10. `plain_http` is the
/// stream's `isPlainHTTPProxyRequest` (flags&0x1000 || mitmSSLRef) — on
/// the TUN path, true exactly when the head sniff parsed HTTP.
/// `None` = 0x4000 swallow, `Some(bytes)` = write-then-close.
pub fn reject_data(name: Option<&str>, value: u64, plain_http: bool) -> Option<Vec<u8>> {
    if let Some(name) = name {
        return reject_data_with_name(name, plain_http);
    }
    let mask = if value & 0x10 != 0 { 63 } else { 15 };
    let v11 = ((value >> 8) as u32) & mask;
    if v11 == 6 {
        return None;
    }
    if !plain_http {
        return Some(reject_none());
    }
    Some(if v11 > 4 {
        match v11 {
            6 | 7 => return None,
            8 => reject_video(),
            _ => reject_200(),
        }
    } else {
        match v11 {
            3 | 4 => reject_gif(),
            1 => reject_dict(),
            2 => reject_array(),
            _ => reject_200(),
        }
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    fn body(resp: &[u8]) -> &[u8] {
        let pos = resp
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .expect("head");
        &resp[pos + 4..]
    }

    fn head(resp: &[u8]) -> String {
        let pos = resp
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .expect("head");
        String::from_utf8_lossy(&resp[..pos + 4]).into_owned()
    }

    #[test]
    fn reject_none_is_the_404_shell() {
        let r = reject_none();
        let h = head(&r);
        assert!(h.starts_with("HTTP/1.1 404 Not Found\r\n"));
        assert!(h.contains("Content-Length: 0\r\n"));
        assert!(h.contains("Content-Type: text/html; charset=UTF-8\r\n"));
        assert!(h.contains("Connection: close\r\n\r\n"));
        assert!(h.contains(" GMT\r\n"));
        assert!(body(&r).is_empty());
    }

    #[test]
    fn reject_200_is_text_plain_empty() {
        let r = reject_200();
        let h = head(&r);
        assert!(h.starts_with("HTTP/1.1 200 OK\r\n"));
        assert!(h.contains("Content-Type: text/plain\r\n"));
        assert!(h.contains("Content-Length: 0\r\n"));
    }

    #[test]
    fn dict_and_array_carry_json_bodies() {
        assert_eq!(body(&reject_dict()), b"{}");
        assert_eq!(body(&reject_array()), b"[]");
        assert!(head(&reject_dict()).contains("Content-Type: application/json\r\n"));
    }

    #[test]
    fn gif_and_video_bodies_are_the_static_blobs() {
        assert_eq!(body(&reject_gif()), GIF_1PX);
        assert!(head(&reject_gif()).contains("Content-Type: image/gif\r\n"));
        assert_eq!(body(&reject_video()), MP4_EMPTY);
        assert!(head(&reject_video()).contains("Content-Type: video/mp4\r\n"));
    }

    #[test]
    fn the_name_table_matches_the_binary() {
        // Each arm is a full-string equality; unknown names → 404.
        assert!(reject_data_with_name("REJECT-DROP", true).is_none());
        assert_eq!(
            body(&reject_data_with_name("REJECT-200", true).unwrap()),
            b""
        );
        assert_eq!(
            body(&reject_data_with_name("REJECT-IMG", true).unwrap()),
            GIF_1PX
        );
        assert_eq!(
            body(&reject_data_with_name("REJECT-TINY-GIF", true).unwrap()),
            GIF_1PX
        );
        assert_eq!(
            body(&reject_data_with_name("REJECT-DICT", true).unwrap()),
            b"{}"
        );
        assert_eq!(
            body(&reject_data_with_name("REJECT-ARRAY", true).unwrap()),
            b"[]"
        );
        assert_eq!(
            body(&reject_data_with_name("REJECT-VIDEO", true).unwrap()),
            MP4_EMPTY
        );
        // A non-HTTP stream always gets the 404 shell regardless of name.
        let r = reject_data_with_name("REJECT-IMG", false).unwrap();
        assert!(head(&r).starts_with("HTTP/1.1 404"));
        // And an unrecognized name on HTTP falls to rejectNoneData too.
        let r = reject_data_with_name("REJECT-WHATEVER", true).unwrap();
        assert!(head(&r).starts_with("HTTP/1.1 404"));
    }

    #[test]
    fn the_value_table_uses_the_subtype_byte() {
        // Config-line REJECT-* rides value byte 1 — reject_option << 8.
        let v = |opt: u64| 0x20 | (opt << 8); // V_REJECT | subtype
        assert_eq!(body(&reject_data(None, v(1), true).unwrap()), b"{}");
        assert_eq!(body(&reject_data(None, v(2), true).unwrap()), b"[]");
        assert_eq!(body(&reject_data(None, v(3), true).unwrap()), GIF_1PX);
        assert_eq!(body(&reject_data(None, v(4), true).unwrap()), GIF_1PX);
        assert!(head(&reject_data(None, v(5), true).unwrap()).starts_with("HTTP/1.1 200"));
        assert!(reject_data(None, v(6), true).is_none(), "DROP swallows");
        assert!(
            reject_data(None, v(7), true).is_none(),
            "NO-DROP swallows on 0x1000"
        );
        assert_eq!(body(&reject_data(None, v(8), true).unwrap()), MP4_EMPTY);
        // Bare REJECT (subtype 0) on HTTP → the 200-empty default.
        let r = reject_data(None, v(0), true).unwrap();
        assert!(head(&r).starts_with("HTTP/1.1 200") && body(&r).is_empty());
        // Non-HTTP: any subtype (except 6/7's early-out) → 404.
        let r = reject_data(None, v(3), false).unwrap();
        assert!(head(&r).starts_with("HTTP/1.1 404"));
        assert!(reject_data(None, v(6), false).is_none());
    }

    #[test]
    fn redirect_answers_302_for_safe_methods_307_otherwise() {
        let r = redirect_response("http://cdn.test/p", true);
        let s = String::from_utf8_lossy(&r);
        assert!(s.starts_with("HTTP/1.1 302 Found\r\n"));
        assert!(s.contains("Location: http://cdn.test/p\r\n"));
        assert!(s.contains("Proxy-Connection: close\r\n"));
        assert!(s.ends_with("\r\n\r\n "));
        let r = redirect_response("http://cdn.test/p", false);
        assert!(String::from_utf8_lossy(&r).starts_with("HTTP/1.1 307 Temporary Redirect"));
    }

    #[test]
    fn the_date_header_formats_rfc1123() {
        let r = reject_none();
        let h = head(&r);
        let line = h
            .lines()
            .find(|l| l.starts_with("Date: "))
            .expect("Date header");
        // "Www, dd Mmm yyyy HH:MM:SS GMT" — spot-check the shape.
        let tail = &line[6..];
        assert_eq!(&tail[3..4], ",");
        assert!(tail.ends_with(" GMT"));
        assert!(MONTHS.iter().any(|m| tail.contains(m)));
    }
}
