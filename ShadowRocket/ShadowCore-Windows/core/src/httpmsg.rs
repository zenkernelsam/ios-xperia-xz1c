//! `DLWHTTPMessage` — the buffered message accumulator the script/rewrite
//! pipeline feeds wire chunks through (`-[DLWHTTPMessage appendData:]`),
//! decodes (`unzipBody`), mutates via rule actions, and reserializes
//! (`messageData`) before the bytes continue.
//!
//! Differences from the splice-based `rewrite_head` path: headers live in a
//! lowercased-key dictionary (first-seen original name kept for output,
//! repeated lines merge into one field's value list), the body is the
//! llhttp-decoded payload (chunk framing already stripped — which is why
//! `unzip_body` then re-runs its manual chunk scan over decoded bytes,
//! bug-for-bug), and a parse error stores the WHOLE offending chunk as
//! `_errData` (the part llhttp already consumed stays parsed AND the chunk
//! is re-emitted) and latches dead.
//!
//! `messageData`'s header order is `NSMutableDictionary` enumeration — the
//! original's order is hash-arbitrary; this clone emits insertion order.

use std::collections::HashMap;

/// One dictionary entry: original-case name from the first occurrence plus
/// every value appended for it.
struct Field {
    name: String,
    values: Vec<String>,
}

/// Body framing once the head closes — llhttp's body states.
enum St {
    /// `Content-Length: n` countdown.
    Fixed(u64),
    /// `Transfer-Encoding: chunked` — payload decoded into `body`, trailer
    /// lines merged into the field dictionary.
    Chunked(ChunkSt),
    /// close-delimited — bytes land in `body` until EOF; never `done`.
    Close,
}

enum ChunkSt {
    /// accumulating a `hex[;ext]` size line
    Size { line: Vec<u8> },
    /// `n` payload bytes left to copy
    Data(u64),
    /// the CRLF after a data block — bytes left to eat
    DataEnd(u8),
    /// trailer head — `line` accumulates, a blank line ends the message
    Trailer { line: Vec<u8> },
}

/// `DLWHTTPMessage` — a parsed message head + decoded body + `_errData`.
pub struct HttpMsg {
    is_request: bool,
    /// `_version` — the "HTTP/x.y" token (`nil` until the head parsed).
    pub version: Option<String>,
    /// `_method` — request line method.
    pub method: Option<String>,
    /// `_URL` — the raw request target (path extracted at serialize).
    pub target: Option<String>,
    /// `_statusCode`.
    pub code: u16,
    /// `_statusLine` — the reason text the parser reported.
    pub reason: Option<String>,
    fields: Vec<Field>,
    index: HashMap<String, usize>,
    /// `_body` — decoded payload bytes.
    pub body: Vec<u8>,
    /// `_errData` — the last chunk that failed to parse, verbatim.
    err: Vec<u8>,
    /// `_location` — bytes consumed without erroring.
    location: usize,
    /// `_isHeaderComplete`
    pub head_done: bool,
    /// `_isComplete` — mirrors the stream parser's `0x8`, which a new
    /// message_begin clears.
    pub done: bool,
    dead: bool,
    st: Option<St>,
    /// partial head/chunk line bytes.
    line_buf: Vec<u8>,
    /// whether the first head line (request/status) has been seen.
    saw_line: bool,
}

impl HttpMsg {
    pub fn request() -> HttpMsg {
        HttpMsg {
            is_request: true,
            version: None,
            method: None,
            target: None,
            code: 0,
            reason: None,
            fields: Vec::new(),
            index: HashMap::new(),
            body: Vec::new(),
            err: Vec::new(),
            location: 0,
            head_done: false,
            done: false,
            dead: false,
            st: None,
            line_buf: Vec::new(),
            saw_line: false,
        }
    }

    pub fn response() -> HttpMsg {
        let mut m = HttpMsg::request();
        m.is_request = false;
        m
    }

    /// `addHeaderField:value:` — lowercased dict key, first name kept,
    /// values appended.
    pub fn add_header(&mut self, name: &str, value: &str) {
        if name.is_empty() {
            return;
        }
        let key = name.to_lowercase();
        if let Some(&i) = self.index.get(&key) {
            self.fields[i].values.push(value.to_string());
        } else {
            self.index.insert(key, self.fields.len());
            self.fields.push(Field {
                name: name.to_string(),
                values: vec![value.to_string()],
            });
        }
    }

    /// `setHeaderField:value:` — replace the field's value list with the
    /// single value; `None` removes the field.
    pub fn set_header(&mut self, name: &str, value: Option<&str>) {
        let key = name.to_lowercase();
        match value {
            Some(v) => {
                if let Some(&i) = self.index.get(&key) {
                    self.fields[i].values.clear();
                    self.fields[i].values.push(v.to_string());
                } else {
                    self.index.insert(key, self.fields.len());
                    self.fields.push(Field {
                        name: name.to_string(),
                        values: vec![v.to_string()],
                    });
                }
            }
            None => {
                if let Some(i) = self.index.remove(&key) {
                    self.fields.remove(i);
                    for ix in self.index.values_mut() {
                        if *ix > i {
                            *ix -= 1;
                        }
                    }
                }
            }
        }
    }

    /// `valueForHeaderField:` — first stored value, case-insensitive.
    pub fn value(&self, name: &str) -> Option<&str> {
        self.index
            .get(&name.to_lowercase())
            .and_then(|&i| self.fields[i].values.first())
            .map(|s| s.as_str())
    }

    /// `valuesForHeaderField:` — every stored value.
    pub fn values(&self, name: &str) -> &[String] {
        match self.index.get(&name.to_lowercase()) {
            Some(&i) => &self.fields[i].values,
            None => &[],
        }
    }

    /// `hasHeaderField:`
    pub fn has_header(&self, name: &str) -> bool {
        self.index.contains_key(&name.to_lowercase())
    }

    /// `setBody:` — replace the decoded body.
    pub fn set_body(&mut self, body: Vec<u8>) {
        self.body = body;
    }

    /// `responseWithStatusCode:` — reset the message into a bare response
    /// carrying the canned status (`http/1.1` literal version, canonical
    /// reason); `executeMockAction:` then loads the mock's headers, a fresh
    /// Content-Length, a Content-Type when the dict has none, and the body.
    pub fn apply_mock(&mut self, m: &crate::rules::MapLocal) {
        self.is_request = false;
        self.code = m.status;
        self.reason = Some(crate::rules::status_reason(m.status).to_string());
        self.version = Some("http/1.1".to_string());
        self.method = None;
        self.target = None;
        self.body.clear();
        self.err.clear();
        self.location = 0;
        self.fields.clear();
        self.index.clear();
        self.st = None;
        self.line_buf.clear();
        self.head_done = false;
        self.done = false;
        self.dead = false;
        self.saw_line = false;
        for (k, v) in &m.headers {
            self.set_header(k, Some(v));
        }
        let body = m.body();
        self.set_header("Content-Length", Some(body.len().to_string().as_str()));
        if !self.has_header("Content-Type") {
            self.add_header("Content-Type", m.content_type());
        }
        self.body = body;
    }

    /// `appendData:` — feed a wire chunk. Returns false on the first parse
    /// error and latches dead: every subsequent chunk overwrites `_errData`.
    /// Bytes consumed before the error stay parsed, so `messageData` can
    /// emit a reserialized head plus the whole offending chunk again.
    pub fn feed(&mut self, chunk: &[u8]) -> bool {
        if self.dead {
            self.err = chunk.to_vec();
            return false;
        }
        match self.run(chunk) {
            Ok(()) => {
                self.location += chunk.len();
                true
            }
            Err(()) => {
                self.dead = true;
                self.err = chunk.to_vec();
                false
            }
        }
    }

    fn run(&mut self, chunk: &[u8]) -> Result<(), ()> {
        let mut i = 0usize;
        while i < chunk.len() {
            match self.st.take() {
                None => i = self.run_head(chunk, i)?,
                Some(st) => i = self.run_body(st, chunk, i)?,
            }
        }
        Ok(())
    }

    /// `on_message_begin` — drop the scalars of the previous message; the
    /// header dictionary survives (a second pipelined head merges into
    /// it). `head_done`/`done` re-arm here — the binary's stream-level
    /// gates (`0x20`/`0x8`) clear at message_begin too, and keeping them
    /// sticky would fire the rewrite gate on a 1xx→final sequence's
    /// second head before its body arrived.
    fn begin_message(&mut self) {
        self.version = None;
        self.method = None;
        self.target = None;
        self.code = 0;
        self.reason = None;
        self.head_done = false;
        self.done = false;
        self.saw_line = false;
        self.line_buf.clear();
    }

    /// Head phase — one terminated line (or the blank terminator) at a time.
    fn run_head(&mut self, chunk: &[u8], i: usize) -> Result<usize, ()> {
        let mut j = i;
        while j < chunk.len() && chunk[j] != b'\n' {
            j += 1;
        }
        if j == chunk.len() {
            self.line_buf.extend_from_slice(&chunk[i..]);
            return Ok(chunk.len());
        }
        let mut line = std::mem::take(&mut self.line_buf);
        line.extend_from_slice(&chunk[i..j]);
        if line.last() == Some(&b'\r') {
            line.pop();
        }
        let next = j + 1;
        if line.is_empty() {
            if !self.saw_line {
                // a leading blank line is tolerated on responses (the
                // keep-alive preamble) but not on requests.
                if self.is_request {
                    return Err(());
                }
                return Ok(next);
            }
            return self.close_head(next);
        }
        if self.head_done {
            // `on_message_begin` fires at the first real token of the
            // next message — a keep-alive preamble CRLF above does not
            // reach here — dropping the previous message's scalars; the
            // header dictionary survives (a pipelined head merges in).
            self.begin_message();
        }
        self.saw_line = true;
        if self.version.is_none() {
            self.parse_first_line(&line).map(|_| next)
        } else {
            self.parse_header_line(&line).map(|_| next)
        }
    }

    /// `on_headers_complete` — pick the body phase the way llhttp does; a
    /// head-only message completes on the spot, and an upgrade pauses the
    /// parser which `appendData:` surfaces as an error.
    fn close_head(&mut self, next: usize) -> Result<usize, ()> {
        self.head_done = true;
        if self.is_request {
            if self.method.as_deref() == Some("CONNECT") || self.has_header("Upgrade") {
                return Err(());
            }
            self.st = cl_te_frame(self, true)?;
            if self.st.is_none() {
                self.done = true;
            }
            return Ok(next);
        }
        if self.code == 101 {
            return Err(());
        }
        if (100..200).contains(&self.code) || self.code == 204 || self.code == 304 {
            self.done = true;
            return Ok(next);
        }
        self.st = cl_te_frame(self, false)?;
        if self.st.is_none() {
            // no CL/TE on a response still yields a close-delimited body —
            // `cl_te_frame` only returns None for a bare `Content-Length: 0`.
            self.done = true;
        }
        Ok(next)
    }

    /// The request or status line.
    fn parse_first_line(&mut self, line: &[u8]) -> Result<(), ()> {
        if self.is_request {
            // METHOD SP target SP HTTP/x.y
            let sp1 = line.iter().position(|&b| b == b' ').ok_or(())?;
            let rest = &line[sp1 + 1..];
            let sp2 = rest.iter().rposition(|&b| b == b' ').ok_or(())?;
            let target = &rest[..sp2];
            let ver = &rest[sp2 + 1..];
            let m = &line[..sp1];
            if target.is_empty() || m.is_empty() || !m.iter().all(|&b| is_tchar(b)) {
                return Err(());
            }
            self.version = Some(parse_version(ver)?);
            self.method = Some(String::from_utf8_lossy(m).into_owned());
            self.target = Some(String::from_utf8_lossy(target).into_owned());
        } else {
            // HTTP/x.y SP code[ SP reason]
            let ver_end = line.iter().position(|&b| b == b' ').ok_or(())?;
            self.version = Some(parse_version(&line[..ver_end])?);
            let rest = &line[ver_end + 1..];
            if rest.len() < 3 || !rest[..3].iter().all(|b| b.is_ascii_digit()) {
                return Err(());
            }
            self.code = (rest[0] - b'0') as u16 * 100
                + (rest[1] - b'0') as u16 * 10
                + (rest[2] - b'0') as u16;
            self.reason = match rest.len() {
                3 => None,
                _ if rest[3] == b' ' => Some(String::from_utf8_lossy(&rest[4..]).into_owned()),
                _ => return Err(()),
            };
        }
        Ok(())
    }

    /// `Name: value` — token name, OWS-trimmed value, no obs-fold; a second
    /// `Content-Length` is a strict llhttp error.
    fn parse_header_line(&mut self, line: &[u8]) -> Result<(), ()> {
        if line.first().map_or(false, |&b| b == b' ' || b == b'\t') {
            return Err(());
        }
        let colon = line.iter().position(|&b| b == b':').ok_or(())?;
        let name = &line[..colon];
        if name.is_empty() || !name.iter().all(|&b| is_tchar(b)) {
            return Err(());
        }
        if name.eq_ignore_ascii_case(b"content-length") && self.has_header("Content-Length") {
            return Err(());
        }
        let mut v = &line[colon + 1..];
        while v.first() == Some(&b' ') || v.first() == Some(&b'\t') {
            v = &v[1..];
        }
        while v.last() == Some(&b' ') || v.last() == Some(&b'\t') {
            v = &v[..v.len() - 1];
        }
        self.add_header(&String::from_utf8_lossy(name), &String::from_utf8_lossy(v));
        Ok(())
    }

    /// Body phases — returns the new offset into `chunk`.
    fn run_body(&mut self, st: St, chunk: &[u8], mut i: usize) -> Result<usize, ()> {
        match st {
            St::Fixed(mut left) => {
                let take = (left as usize).min(chunk.len() - i);
                self.body.extend_from_slice(&chunk[i..i + take]);
                i += take;
                left -= take as u64;
                if left == 0 {
                    self.done = true;
                    self.st = None;
                } else {
                    self.st = Some(St::Fixed(left));
                }
                Ok(i)
            }
            St::Close => {
                self.body.extend_from_slice(&chunk[i..]);
                self.st = Some(St::Close);
                Ok(chunk.len())
            }
            St::Chunked(mut ck) => {
                while i < chunk.len() {
                    match ck {
                        ChunkSt::Size { mut line } => {
                            let b = chunk[i];
                            i += 1;
                            if b == b'\n' {
                                if line.last() == Some(&b'\r') {
                                    line.pop();
                                }
                                let n = chunk_size(&line)?;
                                ck = if n == 0 {
                                    ChunkSt::Trailer { line: Vec::new() }
                                } else {
                                    ChunkSt::Data(n)
                                };
                            } else {
                                line.push(b);
                                if line.len() > 64 {
                                    return Err(());
                                }
                                ck = ChunkSt::Size { line };
                            }
                        }
                        ChunkSt::Data(n) => {
                            let take = (n as usize).min(chunk.len() - i);
                            self.body.extend_from_slice(&chunk[i..i + take]);
                            i += take;
                            let left = n - take as u64;
                            ck = if left == 0 {
                                ChunkSt::DataEnd(2)
                            } else {
                                ChunkSt::Data(left)
                            };
                        }
                        ChunkSt::DataEnd(n) => match chunk[i] {
                            b'\r' | b'\n' => {
                                i += 1;
                                ck = if n == 1 {
                                    ChunkSt::Size { line: Vec::new() }
                                } else {
                                    ChunkSt::DataEnd(n - 1)
                                };
                            }
                            _ => return Err(()),
                        },
                        ChunkSt::Trailer { mut line } => {
                            let b = chunk[i];
                            i += 1;
                            if b == b'\n' {
                                if line.last() == Some(&b'\r') {
                                    line.pop();
                                }
                                if line.is_empty() {
                                    self.done = true;
                                    self.st = None;
                                    return Ok(i);
                                }
                                self.parse_header_line(&line)?;
                                ck = ChunkSt::Trailer { line: Vec::new() };
                            } else {
                                line.push(b);
                                ck = ChunkSt::Trailer { line };
                            }
                        }
                    }
                }
                self.st = Some(St::Chunked(ck));
                Ok(i)
            }
        }
    }

    /// `unzipBody` — the decoded body through the transfer/content encoding
    /// chain, in place. `Transfer-Encoding` carrying `chunked` re-runs the
    /// binary's manual dechunk scan over the ALREADY-decoded body (the
    /// parser dechunked it before `on_body` saw bytes — the extra pass is
    /// the original's own quirk) and clears the TE header; a non-chunked TE
    /// token becomes the encoding when Content-Encoding is absent. Encoding
    /// decode clears `Content-Encoding` and replaces the body on success
    /// only.
    pub fn unzip_body(&mut self) {
        let te = self.value("Transfer-Encoding").map(|s| s.to_string());
        let mut ce = self.value("Content-Encoding").map(|s| s.to_string());
        if let Some(te) = te {
            let mut dechunk = false;
            if te.contains(',') {
                for tok in te.replace(' ', "").split(',') {
                    if tok == "chunked" {
                        dechunk = true;
                    } else if ce.is_none() {
                        ce = Some(tok.to_string());
                    }
                }
            } else if te == "chunked" {
                dechunk = true;
            } else if ce.is_none() {
                ce = Some(te);
            }
            if dechunk {
                self.set_header("Transfer-Encoding", None);
                dechunk_in_place(&mut self.body);
            }
        }
        if let Some(ce) = ce {
            if let Some(decoded) = decode(&ce, &self.body) {
                self.set_header("Content-Encoding", None);
                self.body = decoded;
            }
        }
    }

    /// `messageData` — reserialize the parsed message: first line, every
    /// dictionary field's values (Set-Cookie values run through the `", "`
    /// splitter), the blank line, the body, then `_errData` re-attached.
    /// With nothing parsed (`_location`/`_version`/`_method` all empty) the
    /// raw error bytes come back alone.
    pub fn message_data(&mut self) -> Vec<u8> {
        if self.location == 0 && self.version.is_none() && self.method.is_none() {
            return std::mem::take(&mut self.err);
        }
        let mut out = Vec::new();
        if self.is_request {
            let method = self.method.as_deref().unwrap_or("GET");
            let target = self.target.as_deref().unwrap_or("");
            out.extend_from_slice(
                format!(
                    "{} {} {}\r\n",
                    method,
                    path_only(target),
                    self.version.as_deref().unwrap_or("HTTP/1.1")
                )
                .as_bytes(),
            );
        } else {
            let reason = self
                .reason
                .clone()
                .unwrap_or_else(|| crate::rules::status_reason(self.code).to_string());
            out.extend_from_slice(
                format!(
                    "{} {} {}\r\n",
                    self.version.as_deref().unwrap_or("HTTP/1.1"),
                    self.code,
                    reason
                )
                .as_bytes(),
            );
        }
        for f in &self.fields {
            if f.name.eq_ignore_ascii_case("set-cookie") {
                for v in &f.values {
                    append_set_cookie(&mut out, v.as_bytes());
                }
            } else {
                for v in &f.values {
                    out.extend_from_slice(f.name.as_bytes());
                    out.extend_from_slice(b": ");
                    out.extend_from_slice(v.as_bytes());
                    out.extend_from_slice(b"\r\n");
                }
            }
        }
        out.extend_from_slice(b"\r\n");
        out.extend_from_slice(&self.body);
        out.extend_from_slice(&self.err);
        self.err.clear();
        out
    }
}

/// `HTTP/<digits>.<digits>` — llhttp's version token.
fn parse_version(v: &[u8]) -> Result<String, ()> {
    if v.len() < 8 || !v.starts_with(b"HTTP/") {
        return Err(());
    }
    let dot = v.iter().position(|&b| b == b'.').ok_or(())?;
    if dot <= 5 || dot + 1 >= v.len() {
        return Err(());
    }
    if !v[5..dot].iter().all(|b| b.is_ascii_digit())
        || !v[dot + 1..].iter().all(|b| b.is_ascii_digit())
    {
        return Err(());
    }
    Ok(String::from_utf8_lossy(v).into_owned())
}

/// token chars — `!#$%&'*+-.^_`|~` plus alnum.
fn is_tchar(b: u8) -> bool {
    b.is_ascii_alphanumeric()
        || matches!(
            b,
            b'!' | b'#'
                | b'$'
                | b'%'
                | b'&'
                | b'\''
                | b'*'
                | b'+'
                | b'-'
                | b'.'
                | b'^'
                | b'_'
                | b'`'
                | b'|'
                | b'~'
        )
}

/// `urlparse` path-field extraction — `field_set & UF_PATH` (a `/` after
/// the authority) → emit from the path offset; otherwise the target
/// verbatim (`http://a?x` emits whole — the path bit is unset).
fn path_only(target: &str) -> &str {
    let b = target.as_bytes();
    if b.first().map_or(false, |c| c.is_ascii_alphabetic()) {
        let mut i = 1;
        while i < b.len() && b[i].is_ascii_alphabetic() {
            i += 1;
        }
        if b[i..].starts_with(b"://") {
            let mut p = i + 3;
            while p < b.len() && !matches!(b[p], b'/' | b'?' | b'#') {
                p += 1;
            }
            if p < b.len() && b[p] == b'/' {
                return &target[p..];
            }
        }
    }
    target
}

/// Chunk size line → payload length: hex digits, `;` starts the extension
/// tail which is ignored.
fn chunk_size(line: &[u8]) -> Result<u64, ()> {
    let mut n = 0u64;
    let mut seen = false;
    for &b in line {
        let d = match b {
            b'0'..=b'9' => b - b'0',
            b'a'..=b'f' => b - b'a' + 10,
            b'A'..=b'F' => b - b'A' + 10,
            b';' => break,
            _ => return Err(()),
        };
        seen = true;
        n = n
            .checked_mul(16)
            .and_then(|v| v.checked_add(d as u64))
            .ok_or(())?;
    }
    if seen {
        Ok(n)
    } else {
        Err(())
    }
}

/// The body frame from head fields — chunked TE wins; a bare CL bounds; a
/// second Content-Length or a TE without `chunked` is a strict-parse error;
/// otherwise requests have no body and responses run close-delimited.
fn cl_te_frame(m: &HttpMsg, is_request: bool) -> Result<Option<St>, ()> {
    let mut chunked = false;
    let mut te_seen = false;
    for v in m.values("Transfer-Encoding") {
        te_seen = true;
        for t in v.split(',') {
            if t.trim().eq_ignore_ascii_case("chunked") {
                chunked = true;
            }
        }
    }
    let cl = m.value("Content-Length");
    if te_seen && cl.is_some() {
        return Err(());
    }
    if te_seen {
        if chunked {
            return Ok(Some(St::Chunked(ChunkSt::Size { line: Vec::new() })));
        }
        return Err(());
    }
    if let Some(cl) = cl {
        let n: u64 = cl.trim().parse().map_err(|_| ())?;
        return Ok(if n == 0 { None } else { Some(St::Fixed(n)) });
    }
    if is_request {
        Ok(None)
    } else {
        Ok(Some(St::Close))
    }
}

/// `unzipBody`'s in-place chunk scan over `_body` — `strstr`-style: at each
/// offset, find `\r\n`, NUL-truncate at `;` inside the size line, `strtol`
/// base-16 (leading whitespace skipped, `0x` prefix allowed, whole span
/// must convert), bounds-check `line + CRLF + data + CRLF`, then delete the
/// size line and the data's trailing CRLF. A `0` size truncates. Any
/// malformed line or short buffer bails with the deletions already made.
fn dechunk_in_place(body: &mut Vec<u8>) {
    let mut i = 0usize;
    loop {
        // find "\r\n" at or after i
        let rel = find_crlf(&body[i..]);
        let Some(off) = rel else { break };
        let line_end = i + off;
        // ';' inside the size line truncates it (chunk extension)
        let mut span_end = line_end;
        for p in i + 1..line_end {
            if body[p] == b';' {
                span_end = p;
                break;
            }
        }
        let n = match strtol_hex(&body[i..span_end]) {
            Some(n) => n,
            None => break,
        };
        let line_len = line_end - i;
        if (body.len() as u64) < (line_len + 4) as u64 + n + i as u64 {
            break;
        }
        if n > 0 {
            // drop the CRLF after the data block, then the size line
            let data_end = i + line_len + 2 + n as usize;
            body.drain(data_end..data_end + 2);
            body.drain(i..i + line_len + 2);
            i += n as usize;
        } else {
            body.truncate(i);
        }
        if i >= body.len() {
            break;
        }
    }
}

fn find_crlf(b: &[u8]) -> Option<usize> {
    b.windows(2).position(|w| w == b"\r\n")
}

/// `strtol(_,16)` — leading whitespace, an optional sign, an optional `0x`,
/// then hex digits; the whole span must convert (`*endptr == 0`).
fn strtol_hex(b: &[u8]) -> Option<u64> {
    let mut i = 0;
    while i < b.len() && matches!(b[i], b' ' | b'\t' | b'\x0b' | b'\x0c' | b'\r' | b'\n') {
        i += 1;
    }
    let neg = match b.get(i) {
        Some(b'+') => {
            i += 1;
            false
        }
        Some(b'-') => {
            i += 1;
            true
        }
        _ => false,
    };
    if b[i..].starts_with(b"0x") || b[i..].starts_with(b"0X") {
        i += 2;
    }
    let start = i;
    let mut n = 0u64;
    while i < b.len() {
        let d = match b[i] {
            b'0'..=b'9' => b[i] - b'0',
            b'a'..=b'f' => b[i] - b'a' + 10,
            b'A'..=b'F' => b[i] - b'A' + 10,
            _ => break,
        };
        n = n.wrapping_mul(16).wrapping_add(d as u64);
        i += 1;
    }
    if i == start || i != b.len() || neg {
        // no digits, trailing junk, or negative — the C rejects `-0x…`-style
        // negatives via the `n < 0` check and junk via `*endptr`.
        return None;
    }
    Some(n)
}

/// `Content-Encoding` decode — gzip/deflate(-raw) through zlib semantics,
/// br through brotli, zstd through zstd; anything unrecognized or failing
/// leaves the body as-is (the binary's `nil` decompress result).
fn decode(ce: &str, body: &[u8]) -> Option<Vec<u8>> {
    use std::io::Read;
    let mut out = Vec::new();
    if ce.eq_ignore_ascii_case("gzip") {
        flate2::read::GzDecoder::new(body)
            .read_to_end(&mut out)
            .ok()?;
    } else if ce.eq_ignore_ascii_case("br") {
        brotli_decompressor::Decompressor::new(body, 4096)
            .read_to_end(&mut out)
            .ok()?;
    } else if ce.eq_ignore_ascii_case("zstd") {
        ruzstd::decoding::StreamingDecoder::new(body)
            .ok()?
            .read_to_end(&mut out)
            .ok()?;
    } else if ce.eq_ignore_ascii_case("deflate") || ce.eq_ignore_ascii_case("deflate-raw") {
        flate2::read::ZlibDecoder::new(body)
            .read_to_end(&mut out)
            .ok()?;
    } else {
        return None;
    }
    Some(out)
}

/// `appendSetCookieString:` — re-split a combined Set-Cookie value on
/// `","`-then-spaces boundaries where the next run is a cookie-name (`tchar`
/// run) immediately followed by `=`; each split emits its own
/// `Set-Cookie: <segment>\r\n`.
fn append_set_cookie(out: &mut Vec<u8>, v: &[u8]) {
    if v.is_empty() {
        return;
    }
    let mut seg = 0usize;
    let mut i = 0usize;
    while i < v.len() {
        if v[i] != b',' {
            i += 1;
            continue;
        }
        // skip spaces after the comma
        let mut j = i + 1;
        if j == v.len() {
            break;
        }
        while j < v.len() && v[j] == b' ' {
            j += 1;
        }
        // cookie-name run: alnum or the tchar mask set
        let mut k = j;
        while k < v.len() && (v[k] < 0x80) && is_cookie_run(v[k]) {
            k += 1;
        }
        if k > j && v.get(k) == Some(&b'=') {
            out.extend_from_slice(b"Set-Cookie: ");
            out.extend_from_slice(&v[seg..i]);
            out.extend_from_slice(b"\r\n");
            seg = j;
        }
        i += 1;
    }
    if v.len() > seg {
        out.extend_from_slice(b"Set-Cookie: ");
        out.extend_from_slice(&v[seg..]);
        out.extend_from_slice(b"\r\n");
    }
}

/// The `0x500` runetype mask chars (alnum) plus the extra tchar bits the
/// cookie splitter accepts — same set as `is_tchar` minus none.
fn is_cookie_run(b: u8) -> bool {
    is_tchar(b)
}

/// `executeActionsForMessage:isRequest:` — run the side-matching actions in
/// rule order. Header ops mutate the dictionary (`executeHeaderAction:`);
/// each body action runs `unzipBody` → UTF-8 → `executeWithString:` →
/// re-UTF-8 → `setBody:` + `Content-Length`; a mock action rebuilds the
/// message (`executeMockAction:`) and stops the loop — the binary's
/// `_mockRule` abort. Returns false once a mock fired.
pub fn exec_actions(
    msg: &mut HttpMsg,
    actions: &[crate::rules::RewriteAction],
    is_request: bool,
) -> bool {
    use crate::rules::RewriteAction;
    for a in actions {
        match a {
            RewriteAction::Header {
                response,
                behavior,
                name,
                value,
                replace,
            } if *response == !is_request => {
                exec_header_action(msg, *behavior, name, value, replace.as_ref());
            }
            RewriteAction::Body { response, replaces } if *response == !is_request => {
                msg.unzip_body();
                let Some(s) = utf8_string(&msg.body) else {
                    continue;
                };
                let mut out = s;
                for (re, tpl) in replaces {
                    out = re.replace_all(&out, tpl.as_str()).into_owned();
                }
                msg.body = out.into_bytes();
                msg.set_header("Content-Length", Some(msg.body.len().to_string().as_str()));
            }
            RewriteAction::Jq { response, program } if *response == !is_request => {
                msg.unzip_body();
                let body = crate::jq::run(program, &msg.body);
                msg.body = body;
                msg.set_header("Content-Length", Some(msg.body.len().to_string().as_str()));
            }
            RewriteAction::Mock(m) => {
                msg.apply_mock(m);
                return false;
            }
            _ => {}
        }
    }
    true
}

/// `executeHeaderAction:` — behavior 1 set/add, 2 delete every `|`-separated
/// name, 3 replace only when the field exists, 4 regex-rewrite the existing
/// value.
fn exec_header_action(
    msg: &mut HttpMsg,
    behavior: u8,
    name: &str,
    value: &str,
    replace: Option<&regex::Regex>,
) {
    match behavior {
        1 => msg.set_header(name, Some(value)),
        2 => {
            for n in name.split('|') {
                msg.set_header(n, None);
            }
        }
        3 => {
            if msg.has_header(name) {
                msg.set_header(name, Some(value));
            }
        }
        4 => {
            if let Some(old) = msg.value(name).map(|s| s.to_string()) {
                if let Some(re) = replace {
                    let new = re.replace(&old, value).into_owned();
                    msg.set_header(name, Some(&new));
                }
            }
        }
        _ => {}
    }
}

/// `-[NSString initWithData:encoding:]` — nil on invalid UTF-8, which the
/// caller treats as "skip this body action".
fn utf8_string(b: &[u8]) -> Option<String> {
    String::from_utf8(b.to_vec()).ok()
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::rules::RewriteAction;

    fn req(head: &[u8]) -> HttpMsg {
        let mut m = HttpMsg::request();
        assert!(m.feed(head));
        m
    }

    fn resp(head: &[u8]) -> HttpMsg {
        let mut m = HttpMsg::response();
        assert!(m.feed(head));
        m
    }

    /// Request head → dict parse → `messageData` re-emits the origin-form
    /// path even when the wire target was absolute-form (`url_fields`'s
    /// path bit), headers in first-seen order.
    #[test]
    fn request_head_reserializes_absolute_target_as_path() {
        let mut m = req(b"GET http://a.test:8080/x?y=1 HTTP/1.1\r\nHost: a.test\r\nX-A: 1\r\n\r\n");
        assert!(m.head_done && m.done);
        assert_eq!(m.method.as_deref(), Some("GET"));
        assert_eq!(m.target.as_deref(), Some("http://a.test:8080/x?y=1"));
        let out = String::from_utf8(m.message_data()).unwrap();
        assert!(
            out.starts_with("GET /x?y=1 HTTP/1.1\r\n"),
            "path-only target: {out:?}"
        );
        assert!(out.contains("Host: a.test\r\n"), "{out}");
        assert!(out.contains("X-A: 1\r\n"), "{out}");
        assert!(out.ends_with("\r\n\r\n"), "{out}");
    }

    /// A `http://host` target with no path bit emits verbatim.
    #[test]
    fn target_without_path_emits_whole() {
        let mut m = req(b"GET http://a.test HTTP/1.1\r\nHost: a.test\r\n\r\n");
        let out = String::from_utf8(m.message_data()).unwrap();
        assert!(out.starts_with("GET http://a.test HTTP/1.1\r\n"), "{out:?}");
    }

    /// Response head + split Content-Length body.
    #[test]
    fn response_cl_body_split_feeds() {
        let mut m = HttpMsg::response();
        assert!(m.feed(b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\nX-Z: z\r\n\r\nhel"));
        assert!(m.head_done && !m.done);
        assert!(m.feed(b"lo"));
        assert!(m.done);
        assert_eq!(m.body, b"hello");
        let out = m.message_data();
        let s = String::from_utf8_lossy(&out).into_owned();
        assert!(s.starts_with("HTTP/1.1 200 OK\r\n"), "{s}");
        assert!(s.ends_with("\r\n\r\nhello"), "{s}");
    }

    /// Chunked body: llhttp decodes into `_body`, trailers merge into the
    /// header dict, message completes after the terminating CRLF.
    #[test]
    fn chunked_body_decodes_and_merges_trailer() {
        let mut m = HttpMsg::response();
        assert!(m.feed(b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n"));
        assert!(m.feed(b"5\r\nhello\r\n3;ext=1\r\nbye\r\n0\r\nX-T: t\r\n\r\n"));
        assert!(m.done, "chunked completes on the terminating blank");
        assert_eq!(m.body, b"hellobye");
        assert_eq!(m.value("X-T"), Some("t"));
    }

    /// A response with neither CL nor TE is close-delimited: bytes land in
    /// `_body`, `done` never rises.
    #[test]
    fn close_delimited_body_never_completes() {
        let mut m = resp(b"HTTP/1.1 200 OK\r\nX-A: 1\r\n\r\nabc");
        assert!(!m.done);
        assert!(m.feed(b"def"));
        assert!(!m.done);
        assert_eq!(m.body, b"abcdef");
    }

    /// A 1xx completes its head, then the real response parses in the same
    /// message object — scalars reset at message_begin, dict merges.
    #[test]
    fn informational_then_final_in_one_object() {
        let mut m = HttpMsg::response();
        assert!(m.feed(b"HTTP/1.1 100 Continue\r\nX-Early: e\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok"));
        assert!(m.done);
        assert_eq!(m.code, 200);
        assert_eq!(m.body, b"ok");
        // the 1xx's field merged into the surviving dictionary
        assert_eq!(m.value("X-Early"), Some("e"));
    }

    /// Parse error: the WHOLE offending chunk is `_errData`; bytes parsed
    /// before it stay parsed, so `messageData` re-emits head + the chunk
    /// verbatim. A later chunk overwrites `_errData`.
    #[test]
    fn parse_error_latches_err_data() {
        let mut m = HttpMsg::response();
        assert!(m.feed(b"HTTP/1.1 200 OK\r\nContent-Length: 3\r\n\r\n"));
        // a malformed line while the parser waits for the next message —
        // the whole chunk becomes `_errData`
        assert!(!m.feed(b"ok!\x01badgarbage\r\n\r\n"));
        let out = m.message_data();
        let s = String::from_utf8_lossy(&out).into_owned();
        // the next message's begin cleared the status scalars — the
        // reserialized head carries the surviving dictionary only
        assert!(s.contains("Content-Length: 3\r\n"), "{s}");
        assert!(s.contains("\r\n\r\nok!"), "parsed body kept: {s}");
        assert!(
            s.ends_with("badgarbage\r\n\r\n"),
            "errData re-attached: {s}"
        );
    }

    /// `unzipBody` — `Content-Encoding: gzip` decodes and clears the field.
    #[test]
    fn unzip_gzip_decodes_body() {
        use std::io::Write;
        let mut e = flate2::write::GzEncoder::new(Vec::new(), flate2::Compression::fast());
        e.write_all(b"hello gzip").unwrap();
        let gz = e.finish().unwrap();
        let mut m =
            resp(b"HTTP/1.1 200 OK\r\nContent-Encoding: gzip\r\nContent-Length: 999\r\n\r\n");
        // close-delimited... wait — CL:999 would buffer; feed the gzip body
        // as the whole remaining message and end the test at head_done.
        m.set_body(gz);
        m.unzip_body();
        assert_eq!(m.body, b"hello gzip");
        assert!(!m.has_header("Content-Encoding"));
    }

    /// `unzipBody`'s chunked-TE quirk: it re-runs the manual dechunk over
    /// the stored body (already llhttp-decoded in practice — a no-op when
    /// the payload is not chunk-shaped).
    #[test]
    fn unzip_clears_chunked_te_header() {
        let mut m = resp(b"HTTP/1.1 200 OK\r\n\r\n");
        m.set_header("Transfer-Encoding", Some("chunked"));
        m.body = b"plain payload".to_vec();
        m.unzip_body();
        assert!(!m.has_header("Transfer-Encoding"));
        assert_eq!(m.body, b"plain payload");
    }

    /// `dechunk_in_place` — the binary's own strstr+strtol scan over
    /// chunk-framed bytes.
    #[test]
    fn dechunk_scan() {
        let mut b = b"5\r\nhello\r\n3\r\nbye\r\n0\r\n\r\nrest".to_vec();
        dechunk_in_place(&mut b);
        assert_eq!(b, b"hellobye");
    }

    /// `exec_actions` header ops — add/del/replace/regex on a response.
    #[test]
    fn response_header_actions() {
        let mut m = resp(b"HTTP/1.1 200 OK\r\nServer: orig\r\nX-Del: x\r\n\r\n");
        let acts = vec![
            RewriteAction::Header {
                response: true,
                behavior: 1,
                name: "X-New".into(),
                value: "v".into(),
                replace: None,
            },
            RewriteAction::Header {
                response: true,
                behavior: 2,
                name: "X-Del|X-None".into(),
                value: String::new(),
                replace: None,
            },
            RewriteAction::Header {
                response: true,
                behavior: 3,
                name: "X-Absent".into(),
                value: "no".into(),
                replace: None,
            },
            RewriteAction::Header {
                response: true,
                behavior: 4,
                name: "Server".into(),
                value: "patched".into(),
                replace: Some(regex::Regex::new("ori.").unwrap()),
            },
        ];
        assert!(exec_actions(&mut m, &acts, false));
        assert_eq!(m.value("X-New"), Some("v"));
        assert!(!m.has_header("X-Del"));
        assert!(!m.has_header("X-Absent"));
        assert_eq!(m.value("Server"), Some("patched"));
        // request-flagged actions skip on the response arm
        let req_only = vec![RewriteAction::Header {
            response: false,
            behavior: 1,
            name: "X-Req".into(),
            value: "v".into(),
            replace: None,
        }];
        assert!(exec_actions(&mut m, &req_only, false));
        assert!(!m.has_header("X-Req"));
    }

    /// Body regex rewrite — `executeWithString:` chains templates and the
    /// executor refreshes `Content-Length`.
    #[test]
    fn body_regex_updates_content_length() {
        let mut m = resp(b"HTTP/1.1 200 OK\r\nContent-Length: 3\r\n\r\nabc");
        assert!(m.done);
        let acts = vec![RewriteAction::Body {
            response: true,
            replaces: vec![(regex::Regex::new("b").unwrap(), "LONGER".into())],
        }];
        assert!(exec_actions(&mut m, &acts, false));
        assert_eq!(m.body, b"aLONGERc");
        assert_eq!(m.value("Content-Length"), Some("8"));
    }

    /// jq rewrite — the program transforms the buffered body.
    #[test]
    fn body_jq_rewrites() {
        let mut m = resp(
            b"HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: 17\r\n\r\n{\"count\":1,\"x\":1}",
        );
        let acts = vec![RewriteAction::Jq {
            response: true,
            program: ".count = 2".into(),
        }];
        assert!(exec_actions(&mut m, &acts, false));
        let s = String::from_utf8_lossy(&m.body).into_owned();
        assert!(s.contains("\"count\":2"), "{s}");
        assert_eq!(
            m.value("Content-Length"),
            Some(m.body.len().to_string().as_str())
        );
    }

    /// `executeMockAction:` — the message rebuilds into the canned
    /// response; `exec_actions` reports the mock short-circuit.
    #[test]
    fn mock_action_rebuilds_the_message() {
        let mut m = req(b"GET /x HTTP/1.1\r\nHost: a\r\n\r\n");
        let ml = crate::rules::MapLocal {
            status: 418,
            headers: vec![("X-M".into(), "m".into())],
            data_type: 3,
            file: None,
            mime: None,
            data: b"pot".to_vec(),
        };
        let acts = vec![RewriteAction::Mock(ml)];
        assert!(!exec_actions(&mut m, &acts, true));
        let s = String::from_utf8(m.message_data()).unwrap();
        assert!(s.starts_with("http/1.1 418"), "{s}");
        assert!(s.contains("X-M: m\r\n"), "{s}");
        assert!(s.contains("Content-Length: 3\r\n"), "{s}");
        assert!(s.ends_with("\r\n\r\npot"), "{s}");
    }

    /// Set-Cookie combined values re-split on `, name=` boundaries.
    #[test]
    fn set_cookie_resplits() {
        let mut m = resp(b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n");
        m.set_header(
            "Set-Cookie",
            Some("a=1; Expires=Wed, 01 Jan 2020 00:00:00 GMT, b=2"),
        );
        let out = m.message_data();
        let s = String::from_utf8_lossy(&out).into_owned();
        assert!(
            s.contains("Set-Cookie: a=1; Expires=Wed, 01 Jan 2020 00:00:00 GMT\r\n")
                && s.contains("Set-Cookie: b=2\r\n"),
            "{s}"
        );
    }

    /// A CONNECT/Upgrade request pauses the parser — `appendData` errors
    /// right after the head.
    #[test]
    fn upgrade_request_errors_at_head_close() {
        let mut m = HttpMsg::request();
        assert!(!m.feed(b"CONNECT h:443 HTTP/1.1\r\nHost: h\r\n\r\n"));
    }

    /// Repeated headers merge into one field's value list; the first
    /// `Content-Length` wins and a duplicate errors.
    #[test]
    fn multi_value_headers_merge() {
        let m = resp(
            b"HTTP/1.1 200 OK\r\nContent-Length: 0\r\nSet-Cookie: a=1\r\nSet-Cookie: b=2\r\n\r\n",
        );
        assert!(m.done);
        assert_eq!(
            m.values("set-cookie"),
            &["a=1".to_string(), "b=2".to_string()]
        );
        let mut bad = HttpMsg::response();
        assert!(!bad.feed(b"HTTP/1.1 200 OK\r\nContent-Length: 1\r\nContent-Length: 2\r\n\r\n"));
    }
}
