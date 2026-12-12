"""Host-only CDC opening, cursor replay and proof fault tests; no ports opened."""
import json
import os
from pathlib import Path
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from controller import Artifact
from ramcpu_prefix_evidence import verify as verify_prefix
from serial_capture_evidence import verify as verify_capture
from serial_worker import capture_binding, capture_stream, is_allowed_command, main, open_serial

TOKEN = '0123456789abcdef'
LIBRARY = 'SWEET GLRAM: library read=0 bytes=14784032 fnv=40ec75a3250e80ae ro=1'
RAW = (f'SWEET LOOP READY proto=1 token={TOKEN} mode=graceful pon=0x06\n'
       f'SWEET GLRAM: mount result=0\n{LIBRARY}\nDarwin Kernel Version 22.6.0\n'
       f'SWEET LOOP LIVE proto=1 token={TOKEN}\n').encode()


class CDC:
    def __init__(self, **options):
        if options['port'] is not None:
            raise AssertionError('Constructing an already-open port races its purge')
        self.options = options
        self._dtr = True
        self.port = None
        self.is_open = False
        self.closed = False
        self.writes = []
        self.buffer = RAW
        self.root = None
        self.open_error = False
        self.reads = 0

    @property
    def dtr(self): return self._dtr

    @dtr.setter
    def dtr(self, value):
        if self.is_open and value:
            assert self.root and (self.root/'serial.raw.log').exists(), 'No sink before DTR rise'
        self._dtr = value

    def open(self):
        # Model the Windows configure-then-purge ordering: with DTR high the
        # device transmits and advances its cursor before RX is discarded.
        if self.dtr:
            self.buffer = self.buffer[64:]
        self.is_open = True
        if self.open_error: raise OSError('Partial driver open failed')

    def close(self): self.closed = True; self.is_open = False
    def __enter__(self): return self
    def __exit__(self, *args): self.close()
    def flush(self): pass
    @property
    def in_waiting(self): return min(len(self.buffer), 37)

    def write(self, command):
        self.writes.append(command)
        if command == b'replay\n':
            # Pending old IN precedes cursor reset, producing a second READY.
            self.buffer = self.buffer[:37] + RAW
        elif command == ('fastboot ' + TOKEN + '\n').encode():
            self.buffer += (f'SWEET LOOP ACK FASTBOOT token={TOKEN}\n').encode()

    def read(self, length):
        self.reads += 1
        if not self.buffer: raise OSError('Normal disconnect after captured bytes')
        data = self.buffer[:length]; self.buffer = self.buffer[length:]; return data


class WorkerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        parent = os.environ.get('LILAC_HOST_TEST_STAGING')
        cls.staging = Path(tempfile.mkdtemp(prefix='lilac-serial-worker-test-', dir=parent))

    def setUp(self):
        self.root = self.staging/self._testMethodName
        self.root.mkdir()

    def journal(self):
        events = []
        def event(kind, **data):
            events.append(dict(event=kind, **data))
            (self.root/'serial-events.jsonl').write_text('\n'.join(json.dumps(x) for x in events)+'\n')
        return events, event

    def test_dtr_stays_low_through_purge(self):
        port = open_serial(CDC, 'COM17')
        self.assertFalse(port.dtr)
        self.assertEqual(port.port, 'COM17')
        self.assertTrue(port.options['exclusive'])
        self.assertFalse(port.options['dsrdtr'])
        self.assertEqual(port.buffer, RAW)
        port.close()

    def test_failed_partial_open_is_closed(self):
        port = CDC(port=None)
        port.open_error = True
        with self.assertRaises(OSError): open_serial(lambda **options: port, 'COM17')
        self.assertTrue(port.closed)
        self.assertFalse(port.dtr)

    def test_one_stream_preserves_prefix_and_returns_once(self):
        port = open_serial(CDC, 'COM17'); port.root = self.root
        events, event = self.journal()
        binding = capture_binding(TOKEN)
        event('capture_source', binding=binding)
        event('attached', port='COM17', vid=0x1209, pid=1, dtr=False, exclusive=True)
        (self.root/'serial-commands.jsonl').write_text(json.dumps({'command':f'fastboot {TOKEN}'})+'\n')
        self.assertEqual(capture_stream(port, self.root, TOKEN, event), 0)
        raw = (self.root/'serial.raw.log').read_bytes()
        self.assertTrue(port.closed)
        self.assertTrue(raw.startswith(RAW))
        self.assertEqual(port.writes, [('loop '+TOKEN+'\n').encode(), b'status\n', ('fastboot '+TOKEN+'\n').encode()])
        self.assertEqual(verify_prefix(raw, TOKEN, LIBRARY)['raw_library_reads'], 1)
        self.assertTrue(verify_capture(self.root/'serial-events.jsonl', raw, TOKEN, binding)['one_continuous_current_boot_stream'])
        original_events = list(events)
        cases = []
        changed = [dict(x) for x in events]; changed[1]['dtr'] = True; cases.append(changed)
        changed = [dict(x) for x in events]; changed[1]['port'] = 'COM3'; cases.append(changed)
        changed = [dict(x) for x in events]; changed[2], changed[3] = changed[3], changed[2]; cases.append(changed)
        changed = [dict(x) for x in events]; changed[4]['command'] = 'replay'; cases.append(changed)
        changed = [dict(x) for x in events]; changed[0]['binding'] = {**binding, 'worker_sha256':'0'*64}; cases.append(changed)
        for changed in cases:
            (self.root/'serial-events.jsonl').write_text('\n'.join(json.dumps(x) for x in changed)+'\n')
            with self.assertRaises(AssertionError): verify_capture(self.root/'serial-events.jsonl', raw, TOKEN, binding)
        (self.root/'serial-events.jsonl').write_text('\n'.join(json.dumps(x) for x in original_events)+'\n')
        for changed in (raw.replace(b'Darwin Kernel Version', b''), RAW + raw,
                        raw + b'VERMEER DEBUG: replay retained RAM log\n'):
            with self.assertRaises(AssertionError): verify_capture(self.root/'serial-events.jsonl', changed, TOKEN, binding)

    def test_existing_raw_is_not_truncated_and_port_closes(self):
        port = open_serial(CDC, 'COM17'); port.root = self.root
        (self.root/'serial.raw.log').write_bytes(b'old failure bytes')
        events, event = self.journal()
        with self.assertRaises(FileExistsError): capture_stream(port, self.root, TOKEN, event)
        self.assertEqual((self.root/'serial.raw.log').read_bytes(), b'old failure bytes')
        self.assertFalse(port.dtr)
        self.assertTrue(port.closed)
        self.assertEqual(port.writes, [])

    def test_queued_replay_or_second_loop_is_refused(self):
        for command in ('replay', f'loop {TOKEN}'):
            root = self.root/command.split()[0]; root.mkdir()
            port = open_serial(CDC, 'COM17'); port.root = root
            (root/'serial-commands.jsonl').write_text(json.dumps({'command':command})+'\n')
            events = []
            self.assertEqual(capture_stream(port, root, TOKEN, lambda kind, **data: events.append((kind, data))), 5)
            self.assertTrue(port.closed)
            self.assertNotIn((command+'\n').encode(), port.writes[2:])

    def test_touch_key_command_whitelist_and_guardrails(self):
        for ok in (
            'frame', 'input', 'sample', 'status', 'swipe', f'fastboot {TOKEN}',
            'tap 0 0', 'tap 719 1279', 'tap 360 640 20', 'tap 360 640 2000',
            'swipe 0 0 719 1279', 'swipe 360 1200 360 400 50', 'swipe 360 1200 360 400 3000',
            'key 0', 'key 0 20', 'key 0 500', 'key 1 2000', 'key 2 80', 'key 3 2000',
        ):
            self.assertTrue(is_allowed_command(ok, TOKEN), ok)
        for bad in (
            '', 'replay', f'loop {TOKEN}', 'fastboot wrongtoken', 'fastboot',
            'tap 720 640', 'tap 360 1280', 'tap 360 640 19', 'tap 360 640 2001',
            'tap 01 640', 'tap 360 0640', 'tap -1 640', 'tap 360 640 60 extra',
            'swipe 720 0 0 0', 'swipe 0 1280 0 0', 'swipe 0 0 720 0', 'swipe 0 0 0 1280',
            'swipe 0 0 100 100 49', 'swipe 0 0 100 100 3001', 'swipe 00 0 100 100',
            'key 0 19', 'key 0 501', 'key 0 2000', 'key 1 19', 'key 1 2001', 'key 4 80',
            'key 00 80', 'tap 10 20\n', 'tap 10 20\x00', 'a' * 64, None, 123,
        ):
            self.assertFalse(is_allowed_command(bad, TOKEN), repr(bad))
        root = self.root/'bad-power-key'; root.mkdir()
        port = open_serial(CDC, 'COM17'); port.root = root
        (root/'serial-commands.jsonl').write_text(json.dumps({'command':'key 0 501'})+'\n')
        events = []
        self.assertEqual(capture_stream(port, root, TOKEN, lambda kind, **data: events.append((kind, data))), 5)
        self.assertTrue(port.closed)
        self.assertNotIn(b'key 0 501\n', port.writes)

    def test_changed_source_refused_before_enumeration(self):
        with patch('serial.tools.list_ports.comports') as ports:
            self.assertEqual(main(['--directory', str(self.root), '--token', TOKEN, '--source-sha256', '0'*64]), 6)
            ports.assert_not_called()

    def test_capture_hypothesis_ignores_token_only_changes(self):
        first = dict(source_revision='kernel', cmdline='sweetloop='+TOKEN+' serial=3',
                     serial_capture_binding=capture_binding(TOKEN))
        second_token = '1111111111111111'
        second = {**first, 'cmdline':'sweetloop='+second_token+' serial=3',
                  'serial_capture_binding':capture_binding(second_token)}
        self.assertEqual(Artifact(first).experiment(), Artifact(second).experiment())
        old = {key:value for key,value in first.items() if key!='serial_capture_binding'}
        self.assertNotEqual(Artifact(old).experiment(), Artifact(first).experiment())

    def test_session_bound_event_and_fastboot_session_allowed(self):
        session = 'fedcba9876543210'
        wrong_session = 'aaaaaaaaaaaaaaaa'
        # Whitelist unit checks
        self.assertTrue(is_allowed_command(f'fastboot {session}', TOKEN, session=session))
        self.assertTrue(is_allowed_command(f'fastboot {TOKEN}', TOKEN, session=session))
        self.assertFalse(is_allowed_command(f'fastboot {wrong_session}', TOKEN, session=session))
        self.assertFalse(is_allowed_command(f'fastboot {session}', TOKEN, session=None))
        self.assertFalse(is_allowed_command(f'fastboot {session}', TOKEN, session='short'))
        self.assertFalse(is_allowed_command('fastboot FEDCBA9876543210', TOKEN, session='FEDCBA9876543210'))

        # End-to-end capture_stream with chunked SWEET LOOP LIVE ... session=<16hex>
        raw_with_session = (
            f'SWEET LOOP READY proto=1 token={TOKEN} mode=graceful pon=0x06\n'
            f'Darwin Kernel Version 22.6.0\n'
            f'SWEET LOOP LIVE proto=1 token={TOKEN} session={session} mode=graceful pon=0x06\n'
            f'tail line\n'
        ).encode()
        port = open_serial(CDC, 'COM17')
        port.root = self.root
        port.buffer = raw_with_session
        orig_read = port.read
        cmd_written = {'done': False}
        def read_and_queue(length):
            chunk = orig_read(length)
            if not cmd_written['done'] and len(port.buffer) <= 12:
                cmd_written['done'] = True
                (self.root / 'serial-commands.jsonl').write_text(
                    json.dumps({'command': f'fastboot {session}'}) + '\n', encoding='utf-8'
                )
            return chunk
        port.read = read_and_queue
        events, event = self.journal()
        self.assertEqual(capture_stream(port, self.root, TOKEN, event), 0)
        bound_events = [e for e in events if e['event'] == 'session_bound']
        self.assertEqual(len(bound_events), 1)
        self.assertEqual(bound_events[0]['token'], TOKEN)
        self.assertEqual(bound_events[0]['session'], session)
        self.assertIn((f'fastboot {session}\n').encode(), port.writes)

    def test_session_live_wrong_token_not_bound_and_wrong_session_refused(self):
        session = 'fedcba9876543210'
        other_token = '1111111111111111'
        raw_wrong_tok = (
            f'SWEET LOOP LIVE proto=1 token={other_token} session={session} mode=graceful pon=0x06\n'
            f'padding-line-to-allow-second-read-cycle\n'
        ).encode()
        port = open_serial(CDC, 'COM17')
        port.root = self.root
        port.buffer = raw_wrong_tok
        orig_read = port.read
        queued = {'done': False}
        def read_then_queue(length):
            chunk = orig_read(length)
            if not queued['done']:
                queued['done'] = True
                (self.root / 'serial-commands.jsonl').write_text(
                    json.dumps({'command': f'fastboot {session}'}) + '\n', encoding='utf-8'
                )
            return chunk
        port.read = read_then_queue
        events, event = self.journal()
        self.assertEqual(capture_stream(port, self.root, TOKEN, event), 5)
        self.assertFalse(any(e['event'] == 'session_bound' for e in events))
        self.assertNotIn((f'fastboot {session}\n').encode(), port.writes)


if __name__ == '__main__': unittest.main(verbosity=2)
