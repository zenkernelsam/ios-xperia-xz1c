"""Decode bounded read-only CollectionsPoster observation records from serial logs."""
import re

PREFIX = '|CollectionsPoster| '
MAX_LINE_BYTES = 200

_CONFIG_RE = re.compile(
    r'^SWEET CP CONFIG pid=(\d+) rev=(\d+) installed=(\d+) expected=(\d+)(?: interpose=(\d+))? max_per_api=(\d+) ro=([01])(?: shim=([01]))?$'
)
_CLASS_RE = re.compile(
    r'^SWEET CP CLASS pid=(\d+) name=([A-Za-z0-9_]+) present=([01])$'
)
_EVENT_RE = re.compile(r'^SWEET CP ([A-Z0-9_]+) (.+)$')
_KV_RE = re.compile(r'([a-z_]+)=([^\s]+)')


def _parse_kv(text):
    out = {}
    for k, v in _KV_RE.findall(text):
        out[k] = v
    return out


def inspect_scope(scope, require_config=True):
    exec_count = 0
    installed_lines = 0
    configs = []
    classes = {}
    events = []
    surf_lines = []
    exceptions = []
    pui_methods = []
    max_cp_line_len = 0

    for raw_line in scope.splitlines():
        line = raw_line.rstrip('\r')
        if line == 'exec CollectionsPoster':
            exec_count += 1
            continue
        if line.startswith('SWEET SURF: CollectionsPoster '):
            surf_lines.append(line)
            continue
        if line.startswith(PREFIX):
            body = line[len(PREFIX):]
        elif line.startswith('SWEET CP '):
            body = line
        elif line.startswith('SWEET EXCEPTION '):
            body = line
        else:
            continue

        if body == 'SWEET EXCEPTION observer installed process=CollectionsPoster limit=16 original_chain=1':
            installed_lines += 1
            continue
        if body.startswith('SWEET EXCEPTION '):
            exceptions.append(body)
            continue
        if not body.startswith('SWEET CP '):
            continue

        total_len = len(line.encode('utf-8'))
        if total_len > max_cp_line_len:
            max_cp_line_len = total_len
        if len(body.encode('utf-8')) > MAX_LINE_BYTES:
            raise ValueError(f'CollectionsPoster record exceeds {MAX_LINE_BYTES}B budget: {len(body)}')

        m = _CONFIG_RE.match(body)
        if m:
            configs.append(dict(
                pid=int(m.group(1)),
                revision=int(m.group(2)),
                installed=int(m.group(3)),
                expected=int(m.group(4)),
                interpose=int(m.group(5)) if m.group(5) is not None else 0,
                max_per_api=int(m.group(6)),
                read_only=bool(int(m.group(7))),
                shim=bool(int(m.group(8))) if m.group(8) is not None else False,
            ))
            continue

        m = _CLASS_RE.match(body)
        if m:
            classes[m.group(2)] = bool(int(m.group(3)))
            continue

        m = _EVENT_RE.match(body)
        if not m:
            raise ValueError(f'Unrecognized SWEET CP record: {body}')
        kind, rest = m.group(1), m.group(2)
        kv = _parse_kv(rest)
        if kind == 'PUI_METH':
            pui_methods.append(kv)
        else:
            events.append(dict(kind=kind, **kv))

    if require_config and not configs:
        raise ValueError('No SWEET CP CONFIG record found in scope')

    counts_by_kind = {}
    for ev in events:
        k = ev['kind']
        counts_by_kind[k] = counts_by_kind.get(k, 0) + 1

    all_readonly = all(c['read_only'] for c in configs) if configs else True
    return dict(
        target_process='CollectionsPoster',
        exec_count=exec_count,
        observer_installed_count=installed_lines,
        configs=configs,
        classes=classes,
        pui_methods=pui_methods,
        event_count=len(events),
        counts_by_kind=counts_by_kind,
        events=events,
        surf_lines=surf_lines,
        exception_lines=exceptions,
        max_cp_line_bytes=max_cp_line_len,
        read_only=all_readonly,
    )


def verify(text, token, require_config=True):
    start = 'SWEET LOOP LIVE proto=1 token=' + token
    ack = 'SWEET LOOP ACK FASTBOOT token=' + token
    assert text.count(start) == 1 and text.count(ack) == 1, 'Missing unique LIVE/ACK framing'
    begin, end = text.index(start), text.index(ack)
    assert begin < end
    scope = text[begin:end]
    assert 'SWEET ENV: CollectionsPoster += DYLD_INSERT_LIBRARIES=/dev/sglram/e' in scope, \
        'CollectionsPoster DYLD_INSERT_LIBRARIES env missing'
    return inspect_scope(scope, require_config=require_config)
