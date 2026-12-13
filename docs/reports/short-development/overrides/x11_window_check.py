"""Small X11 helper for actual keyboard/window checks; no game-state mutations."""
import ctypes as C, ctypes.util, time
from PIL import Image
X=C.CDLL(ctypes.util.find_library('X11'));T=C.CDLL(ctypes.util.find_library('Xtst'))
D=C.c_void_p;W=C.c_ulong
X.XOpenDisplay.argtypes=[C.c_char_p];X.XOpenDisplay.restype=D
X.XDefaultRootWindow.argtypes=[D];X.XDefaultRootWindow.restype=W
X.XQueryTree.argtypes=[D,W,C.POINTER(W),C.POINTER(W),C.POINTER(C.POINTER(W)),C.POINTER(C.c_uint)]
X.XFetchName.argtypes=[D,W,C.POINTER(C.c_void_p)]
X.XFree.argtypes=[C.c_void_p]
X.XGetGeometry.argtypes=[D,W,C.POINTER(W),C.POINTER(C.c_int),C.POINTER(C.c_int),C.POINTER(C.c_uint),C.POINTER(C.c_uint),C.POINTER(C.c_uint),C.POINTER(C.c_uint)]
X.XTranslateCoordinates.argtypes=[D,W,W,C.c_int,C.c_int,C.POINTER(C.c_int),C.POINTER(C.c_int),C.POINTER(W)]
X.XInternAtom.argtypes=[D,C.c_char_p,C.c_int];X.XInternAtom.restype=W
X.XGetWindowProperty.argtypes=[D,W,W,C.c_long,C.c_long,C.c_int,W,C.POINTER(W),C.POINTER(C.c_int),C.POINTER(W),C.POINTER(W),C.POINTER(C.c_void_p)]
X.XSetInputFocus.argtypes=[D,W,C.c_int,W];X.XRaiseWindow.argtypes=[D,W];X.XFlush.argtypes=[D]
X.XStringToKeysym.argtypes=[C.c_char_p];X.XStringToKeysym.restype=W
X.XKeysymToKeycode.argtypes=[D,W];X.XKeysymToKeycode.restype=C.c_ubyte
T.XTestFakeKeyEvent.argtypes=[D,C.c_uint,C.c_int,W];T.XTestFakeButtonEvent.argtypes=[D,C.c_uint,C.c_int,W];T.XTestFakeMotionEvent.argtypes=[D,C.c_int,C.c_int,C.c_int,W]
X.XResizeWindow.argtypes=[D,W,C.c_uint,C.c_uint]
class XImage(C.Structure):
 _fields_=[('width',C.c_int),('height',C.c_int),('xoffset',C.c_int),('format',C.c_int),('data',C.c_void_p),('byte_order',C.c_int),('bitmap_unit',C.c_int),('bitmap_bit_order',C.c_int),('bitmap_pad',C.c_int),('depth',C.c_int),('bytes_per_line',C.c_int),('bits_per_pixel',C.c_int),('red_mask',W),('green_mask',W),('blue_mask',W)]
X.XGetImage.argtypes=[D,W,C.c_int,C.c_int,C.c_uint,C.c_uint,W,C.c_int];X.XGetImage.restype=C.POINTER(XImage)
X.XDestroyImage.argtypes=[C.POINTER(XImage)]
d=X.XOpenDisplay(None);assert d;root=X.XDefaultRootWindow(d)
def title(w):
 p=C.c_void_p();X.XFetchName(d,w,C.byref(p))
 if not p.value:return ''
 s=C.string_at(p).decode(errors='replace');X.XFree(p);return s
def pid(w):
 a=W();f=C.c_int();n=W();b=W();p=C.c_void_p()
 X.XGetWindowProperty(d,w,X.XInternAtom(d,b'_NET_WM_PID',0),0,1,0,0,C.byref(a),C.byref(f),C.byref(n),C.byref(b),C.byref(p))
 v=C.cast(p,C.POINTER(W))[0] if p.value and n.value else 0
 if p.value:X.XFree(p)
 return v
def windows():
 out=[];todo=[root]
 while todo:
  w=todo.pop();a=W();b=W();kids=C.POINTER(W)();n=C.c_uint()
  if X.XQueryTree(d,w,C.byref(a),C.byref(b),C.byref(kids),C.byref(n)):
   todo.extend(kids[i] for i in range(n.value))
   if kids:X.XFree(kids)
  t=title(w)
  if t:out.append((w,pid(w),t))
 return out
def find(name,owner=None):
 return next((w for w,p,t in windows() if name in t and (owner is None or p==owner)),None)
def geometry(w):
 a=W();x=C.c_int();y=C.c_int();width=C.c_uint();height=C.c_uint();border=C.c_uint();depth=C.c_uint()
 X.XGetGeometry(d,w,C.byref(a),C.byref(x),C.byref(y),C.byref(width),C.byref(height),C.byref(border),C.byref(depth))
 X.XTranslateCoordinates(d,w,root,0,0,C.byref(x),C.byref(y),C.byref(a));return x.value,y.value,width.value,height.value
def focus(w):X.XRaiseWindow(d,w);X.XSetInputFocus(d,w,1,0);X.XFlush(d);time.sleep(.12)
def key(name,down):T.XTestFakeKeyEvent(d,X.XKeysymToKeycode(d,X.XStringToKeysym(name.encode())),down,0)
def press(name,mod=None):
 if mod:key(mod,1)
 key(name,1);X.XFlush(d);time.sleep(.07);key(name,0)
 if mod:key(mod,0)
 X.XFlush(d);time.sleep(.07)
def click(w,x,y):
 focus(w);ox,oy,_,_=geometry(w);T.XTestFakeMotionEvent(d,-1,ox+x,oy+y,0);T.XTestFakeButtonEvent(d,1,1,0);X.XFlush(d);time.sleep(.07);T.XTestFakeButtonEvent(d,1,0,0);X.XFlush(d);time.sleep(.15)
def text(value):
 special={' ':('space',False),'_':('minus',True),':':('semicolon',True),'.':('period',False),'/':('slash',False),'-':('minus',False),'\\':('backslash',False)}
 for c in value:
  name,shift=special.get(c,(c.lower(),c.isupper()))
  if shift:key('Shift_L',1)
  key(name,1);key(name,0)
  if shift:key('Shift_L',0)
 X.XFlush(d);time.sleep(.15)
def capture(w,path):
 _,_,width,height=geometry(w);p=X.XGetImage(d,w,0,0,width,height,W(-1).value,2);assert p
 a=p.contents;assert a.bits_per_pixel==32
 Image.frombytes('RGB',(width,height),C.string_at(a.data,a.bytes_per_line*height),'raw','BGRX',a.bytes_per_line,1).save(path);X.XDestroyImage(p)
if __name__=='__main__':print(windows())
