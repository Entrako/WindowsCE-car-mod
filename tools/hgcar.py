#!/usr/bin/env python3
"""hgcar - talk to the Hyundai HG head unit's file door (WIFITEST 2.8+, port 8080) from the Mac.
Needs only Python 3. The car must be running WIFITEST and the Mac must be on the same Wi-Fi.

  hgcar info                      unit status (memory, disk, viewers, ...)
  hgcar ls [DIR]                  list a folder (default /DiskA3/dev)
  hgcar put LOCAL [REMOTE]        upload (REMOTE may be a folder ending in /; default /DiskA3/dev/)
  hgcar get REMOTE [LOCAL]        download
  hgcar run REMOTE [ARGS...]      start a program, prints its pid
  hgcar ps                        running programs
  hgcar kill PID                  stop a program
  hgcar rm PATH | mkdir PATH | mv FROM TO
  hgcar shot [FILE.png]           screenshot of the 800x480 screen (default car.png)
  hgcar tap X Y | drag X Y X2 Y2 | key VK
  hgcar log [all]                 session log (all = the lasting log on the unit)
  hgcar stop                      end sharing on the car (closes this door too)

Environment: HG_HOST (the car's address) and HG_KEY (the file door key) must be set."""
import os, sys, time, urllib.request, urllib.parse, urllib.error

HOST = os.environ['HG_HOST']; KEY = os.environ['HG_KEY']
BASE = 'http://%s:8080' % HOST

def call(path, data=None, timeout=120, **q):
    q['k'] = KEY
    url = BASE + path + '?' + urllib.parse.urlencode(q)
    req = urllib.request.Request(url, data=data, method='POST' if data is not None else 'GET')
    if data is not None: req.add_header('Content-Type', 'application/octet-stream')
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r: return r.read()
    except urllib.error.HTTPError as e: sys.exit('car says: %s' % e.read().decode('utf-8', 'replace').strip())
    except OSError as e: sys.exit('cannot reach the car at %s (%s) - is WIFITEST sharing and the Mac on the car\'s Wi-Fi?' % (HOST, e))

def out(b): sys.stdout.write(b.decode('utf-8', 'replace'))

def main(a):
    if not a or a[0] in ('-h', '--help', 'help'): print(__doc__); return
    c, r = a[0], a[1:]
    if c == 'info': out(call('/info'))
    elif c == 'ls': out(call('/ls', p=r[0] if r else '/DiskA3/dev', fmt='txt'))
    elif c == 'put':
        local = r[0]; remote = r[1] if len(r) > 1 else '/DiskA3/dev/'
        if remote.endswith('/') or remote.endswith('\\'): remote += os.path.basename(local)
        data = open(local, 'rb').read(); t = time.time()
        out(call('/put', data=data, p=remote)); print('(%.1f s)' % (time.time() - t))
    elif c == 'get':
        remote = r[0]; local = r[1] if len(r) > 1 else os.path.basename(remote.replace('\\', '/'))
        d = call('/get', p=remote); open(local, 'wb').write(d); print('%d bytes -> %s' % (len(d), local))
    elif c == 'run': out(call('/run', p=r[0], a=' '.join(r[1:])))
    elif c == 'ps': out(call('/ps', fmt='txt'))
    elif c == 'kill': out(call('/kill', pid=r[0]))
    elif c == 'rm': out(call('/del', p=r[0], fmt='txt'))
    elif c == 'mkdir': out(call('/mkdir', p=r[0], fmt='txt'))
    elif c == 'mv': out(call('/mv', p=r[0], to=r[1], fmt='txt'))
    elif c == 'shot':
        f = r[0] if r else 'car.png'; d = call('/shot.png'); open(f, 'wb').write(d); print('%d bytes -> %s' % (len(d), f))
    elif c == 'tap': out(call('/tap', x=r[0], y=r[1]))
    elif c == 'drag': out(call('/drag', x=r[0], y=r[1], x2=r[2], y2=r[3]))
    elif c == 'key': out(call('/key', vk=r[0]))
    elif c == 'log': out(call('/log', all=1) if r and r[0] == 'all' else call('/log'))
    elif c == 'stop': out(call('/stop', confirm=1))
    else: sys.exit('unknown command %r - try: hgcar help' % c)

if __name__ == '__main__': main(sys.argv[1:])
