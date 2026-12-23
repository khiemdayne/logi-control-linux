"""Real headless service lifecycle + GUI detach against a fake active service.
No physical input is read or emitted.
"""
import json, os, pathlib, socket, subprocess, sys, tempfile, threading, time
binary = os.path.abspath(sys.argv[1])
with tempfile.TemporaryDirectory() as temp:
    runtime = pathlib.Path(temp) / 'runtime'; runtime.mkdir(mode=0o700)
    env = dict(os.environ, XDG_RUNTIME_DIR=str(runtime), XDG_CONFIG_HOME=temp+'/config', XDG_DATA_HOME=temp+'/data', QT_QPA_PLATFORM='offscreen')
    path = str(runtime / 'lift-control-service.socket')
    children = []
    def spawn(*args):
        p = subprocess.Popen([binary, *args], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        children.append(p); return p
    def rpc(command, **extra):
        with socket.socket(socket.AF_UNIX) as s:
            s.settimeout(3); s.connect(path)
            s.sendall(json.dumps(dict(command=command, **extra)).encode()+b'\n')
            data=b''
            while b'\n' not in data:
                part=s.recv(65536)
                if not part: raise AssertionError('missing IPC reply')
                data+=part
            return json.loads(data.split(b'\n')[0])
    def wait_for(test, timeout=5):
        until=time.monotonic()+timeout
        while time.monotonic()<until:
            if test(): return
            time.sleep(.025)
        raise AssertionError('timed out waiting for service state')
    fake = None; thread = None; done = threading.Event(); counts={'status':0,'stop':0,'start':0}
    try:
        daemon=spawn('--daemon','--no-hardware')
        wait_for(lambda: os.path.exists(path))
        assert rpc('status')['ok'] and rpc('status')['api'] >= 3
        assert not rpc('ring-select', token='stale-token', index=0)['ok'], 'stale ring token accepted'
        assert not (os.stat(path).st_mode & 0o077), 'socket accessible to other users'
        duplicate=spawn('--daemon','--no-hardware'); assert duplicate.wait(3)==0
        assert not rpc('unknown')['ok']
        assert not rpc('start', profile={})['ok'], 'no-hardware service touched hardware'
        ui=spawn('--no-hardware'); wait_for(lambda: (runtime/'lift-control-ui.socket').exists())
        ui.terminate(); assert ui.wait(5)==0
        assert daemon.poll() is None and rpc('status')['ok'], 'GUI exit killed headless service'
        rpc('shutdown'); assert daemon.wait(5)==0
        # A fake active backend lets the real GUI exercise attach/detach without uinput.
        if os.path.exists(path): os.unlink(path)
        fake=socket.socket(socket.AF_UNIX); fake.bind(path); fake.listen(); fake.settimeout(.1)
        device={'path':'/dev/hidraw99','slot':2,'unitId':'test-unit','name':'Lift','dpi':1000,'controlsFeature':9,'dpis':[1000], 'controls':[{'cid':c,'flags':0x130} for c in (0x52,0x53,0x56,0xfd)]}
        def serve():
            while not done.is_set():
                try: client,_=fake.accept()
                except socket.timeout: continue
                except OSError: return
                with client:
                    client.settimeout(2); data=b''
                    try:
                        while b'\n' not in data:
                            part=client.recv(65536)
                            if not part: break
                            data+=part
                        cmd=json.loads(data)['command']; counts[cmd]=counts.get(cmd,0)+1
                        client.sendall(json.dumps({'api':1,'ok':True,'running':True,'ready':True,'success':True,'device':device,'automatic':False,'recovery':0}).encode()+b'\n')
                    except (OSError,ValueError): pass
        thread=threading.Thread(target=serve); thread.start()
        for _ in range(2):
            before=counts['status']; ui=spawn()
            wait_for(lambda: counts['status']>=before+3)
            ui.terminate(); assert ui.wait(5)==0, ui.stderr.read().decode()
            assert counts['stop']==0 and counts['start']==0, 'GUI exit stopped or replaced active service'
        stop=subprocess.run([binary,'--service-stop'],env=env,capture_output=True,timeout=5)
        assert stop.returncode==0 and counts['stop']==1, 'explicit Stop not sent to backend'
    finally:
        done.set()
        if thread: thread.join(3)
        if fake: fake.close()
        for child in children:
            if child.poll() is None:
                child.terminate()
                try: child.wait(5)
                except subprocess.TimeoutExpired: child.kill(); child.wait()
