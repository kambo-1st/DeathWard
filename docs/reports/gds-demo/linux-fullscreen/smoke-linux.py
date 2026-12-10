from pathlib import Path
import subprocess,time,json,ctypes as C
r=Path(__file__).resolve().parent
package=Path('/mnt/c/Users/bohus/AppData/Local/Roughshod/gds-packages/roughshod-gds-linux-x64-20261210-fullscreen-fix')
logpath=r/'linux-package-launch.log'
with logpath.open('w') as log:
    p=subprocess.Popen([str(package/'game/deathward'),'--gds-demo','--fullscreen','--gds-data-dir',str(package.parent/'fullscreen-linux-smoke-data')],cwd='/tmp',stdout=log,stderr=subprocess.STDOUT)
    started=time.monotonic()
    while p.poll() is None and time.monotonic()-started<10:
        time.sleep(1)
        if 'GDS: Attract trailer started' in logpath.read_text(errors='replace'):break
    data=logpath.read_text(errors='replace')
    result={'pid':p.pid,'alive':p.poll() is None,'unrelated_cwd':'/tmp','seconds_until_observation':round(time.monotonic()-started,2),'idle_reset':'GDS: Idle visitor reset' in data,'trailer_started':'GDS: Attract trailer started' in data,'audio_initialized':'AUDIO: Device initialized successfully' in data}
    # Request the ordinary X11 window-close action on this process only.
    x=C.CDLL('libX11.so.6');U=C.c_ulong;I=C.c_int;P=C.c_void_p
    x.XOpenDisplay.argtypes=[C.c_char_p];x.XOpenDisplay.restype=P
    x.XDefaultRootWindow.argtypes=[P];x.XDefaultRootWindow.restype=U
    x.XInternAtom.argtypes=[P,C.c_char_p,I];x.XInternAtom.restype=U
    x.XQueryTree.argtypes=[P,U,C.POINTER(U),C.POINTER(U),C.POINTER(C.POINTER(U)),C.POINTER(C.c_uint)]
    x.XGetWindowProperty.argtypes=[P,U,U,C.c_long,C.c_long,I,U,C.POINTER(U),C.POINTER(I),C.POINTER(U),C.POINTER(U),C.POINTER(P)]
    x.XFree.argtypes=[P];x.XFlush.argtypes=[P];x.XCloseDisplay.argtypes=[P]
    d=x.XOpenDisplay(None)
    if not d:raise RuntimeError('No X display for closing test window')
    pidatom=x.XInternAtom(d,b'_NET_WM_PID',0)
    def windows(w,depth=0):
        yield w
        if depth>5:return
        root=U();parent=U();children=C.POINTER(U)();count=C.c_uint()
        if x.XQueryTree(d,w,C.byref(root),C.byref(parent),C.byref(children),C.byref(count)):
            ids=[children[i] for i in range(count.value)]
            if children:x.XFree(children)
            for child in ids:yield from windows(child,depth+1)
    target=None
    for w in windows(x.XDefaultRootWindow(d)):
        actual=U();fmt=I();n=U();left=U();prop=P()
        if x.XGetWindowProperty(d,w,pidatom,0,1,0,0,C.byref(actual),C.byref(fmt),C.byref(n),C.byref(left),C.byref(prop))==0 and prop:
            owner=C.cast(prop,C.POINTER(U))[0] if n.value and fmt.value==32 else 0
            x.XFree(prop)
            if owner==p.pid:target=w;break
    class Message(C.Structure):
        _fields_=[('type',I),('serial',U),('send_event',I),('display',P),('window',U),('message_type',U),('format',I),('data',C.c_long*5)]
    class Event(C.Union):_fields_=[('message',Message),('padding',C.c_long*24)]
    if target:
        atom=x.XInternAtom(d,b'_NET_WM_STATE',0)
        full=x.XInternAtom(d,b'_NET_WM_STATE_FULLSCREEN',0)
        actual=U();fmt=I();n=U();left=U();prop=P()
        states=[]
        if x.XGetWindowProperty(d,target,atom,0,64,0,0,C.byref(actual),C.byref(fmt),C.byref(n),C.byref(left),C.byref(prop))==0 and prop:
            if fmt.value==32:states=[C.cast(prop,C.POINTER(U))[i] for i in range(n.value)]
            x.XFree(prop)
        result['window_manager_fullscreen']=full in states
        e=Event();e.message=Message(33,0,1,d,target,x.XInternAtom(d,b'WM_PROTOCOLS',0),32,(C.c_long*5)(x.XInternAtom(d,b'WM_DELETE_WINDOW',0),0,0,0,0))
        x.XSendEvent.argtypes=[P,U,I,C.c_long,C.POINTER(Event)]
        result['close_requested']=bool(x.XSendEvent(d,target,0,0,C.byref(e)));x.XFlush(d)
    else:result['close_requested']=False
    try:result['exit_code']=p.wait(timeout=15)
    except subprocess.TimeoutExpired:
        p.terminate();p.wait(timeout=10);result['forced_stop']=True
    x.XCloseDisplay(d)
    (r/'linux-package-launch.json').write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result),flush=True)
    assert all(result.get(k) for k in ('alive','audio_initialized','close_requested','window_manager_fullscreen')) and result.get('exit_code')==0,result
