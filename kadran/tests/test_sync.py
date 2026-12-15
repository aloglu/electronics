import os, pty, sys, select, threading
from unittest.mock import patch
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import sync

def run(options, replies):
    master,slave=pty.openpty()
    received=[]
    def board():
        for reply in replies:
            if not select.select([master],[],[],3)[0]:
                return
            data=b''
            while not data.endswith(b'\n'):
                data+=os.read(master,256)
            received.append(data.strip())
            os.write(master,reply+b'\r\n')
    thread=threading.Thread(target=board)
    thread.start()
    try:
        with patch.object(sys,'argv',['sync.py','--port',os.ttyname(slave),*options]), patch('sys.stdin.isatty',return_value=True), patch('builtins.input',return_value='Test network'), patch('getpass.getpass',return_value='test-only'):
            try:
                sync.main()
            except SystemExit as exc:
                assert replies[-1]==b'ERROR' and 'rejected' in str(exc)
            else:
                assert replies[-1]!=b'ERROR'
        thread.join()
        assert not select.select([master],[],[],0)[0]
        return received
    finally:
        os.close(master)
        os.close(slave)

hello=b'NEONDECK/1'
assert run(['--wifi'],[b'ERROR'])==[b'NEON?']
assert run(['--forget'],[hello,b'OK'])==[b'NEON?',b'FORGET']
with patch.object(Path,'read_bytes',return_value=b'TZif2\n<+03>-3\n'):
    lines=run(['--wifi'],[hello]+[b'OK']*3)
assert lines[:2]==[b'NEON?',b'ZLOC-3']
assert lines[2][:1]==b'T' and len(lines[2])==15
assert lines[3]==b'WTest network\ttest-only'
assert run(['--zone','UTC0'],[hello,b'OK',b'OK'])[:2]==[b'NEON?',b'ZUTC0']
lines=run(['--zone','UTC0','--location','41.01,28.98'],[hello]+[b'OK']*3)
assert lines[:3]==[b'NEON?',b'ZUTC0',b'L41.0100,28.9800'] and lines[3][:1]==b'T'
assert run(['--zone','UTC0','--no-location'],[hello]+[b'OK']*3)[2]==b'L'
