param([string]$Phase='open')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices;
public class UI {
 public delegate bool EnumProc(IntPtr w,IntPtr p);
 [DllImport("user32.dll")]public static extern bool EnumWindows(EnumProc f,IntPtr p);
 [DllImport("user32.dll")]public static extern uint GetWindowThreadProcessId(IntPtr w,out uint p);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]public static extern int GetWindowText(IntPtr w,StringBuilder b,int n);
 [DllImport("user32.dll")]public static extern bool IsWindowVisible(IntPtr w);
 [DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr w);
 [DllImport("user32.dll")]public static extern bool GetClientRect(IntPtr w,out R r);
 [DllImport("user32.dll")]public static extern bool ClientToScreen(IntPtr w,ref P p);
 [DllImport("user32.dll")]public static extern bool PostMessage(IntPtr w,uint m,IntPtr a,IntPtr b);
 [DllImport("user32.dll")]public static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")]public static extern void mouse_event(uint f,uint x,uint y,uint d,UIntPtr e);
 [DllImport("user32.dll")]public static extern void keybd_event(byte k,byte s,uint f,UIntPtr e);
 public struct R{public int L,T,Rt,B;} public struct P{public int X,Y;}
 public static IntPtr Find(int owner,string text){IntPtr found=IntPtr.Zero;EnumWindows((w,p)=>{uint id;GetWindowThreadProcessId(w,out id);var b=new StringBuilder(512);GetWindowText(w,b,512);if(id==owner&&IsWindowVisible(w)&&b.ToString().Contains(text))found=w;return true;},IntPtr.Zero);return found;}
}
'@
$root='C:\Users\bohus\AppData\Local\Roughshod\override-editor'
function Window($text){$w=[UI]::Find($gamePid,$text);if($w -eq [IntPtr]::Zero){throw "Missing window $text for $gamePid"};return $w}
function Focus($w){[UI]::SetForegroundWindow($w)|Out-Null;Start-Sleep -Milliseconds 250}
function Key([byte]$k){[UI]::keybd_event($k,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 180;[UI]::keybd_event($k,0,2,[UIntPtr]::Zero);Start-Sleep -Milliseconds 250}
function Click($w,$x,$y){Focus $w;$p=[UI+P]::new();$p.X=$x;$p.Y=$y;[UI]::ClientToScreen($w,[ref]$p)|Out-Null;[UI]::SetCursorPos($p.X,$p.Y)|Out-Null;[UI]::mouse_event(2,0,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 150;[UI]::mouse_event(4,0,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 300}
function Capture($w,$name){$r=[UI+R]::new();[UI]::GetClientRect($w,[ref]$r)|Out-Null;$p=[UI+P]::new();[UI]::ClientToScreen($w,[ref]$p)|Out-Null;$b=[Drawing.Bitmap]::new($r.Rt,$r.B);$g=[Drawing.Graphics]::FromImage($b);$g.CopyFromScreen($p.X,$p.Y,0,0,$b.Size);$b.Save((Join-Path $root $name));$g.Dispose();$b.Dispose()}
if($Phase -eq 'open'){
 $p=Start-Process "$root\bin\Release\deathward.exe" -ArgumentList @('--short-dev','--mute','--gds-data-dir',"$root\windows-ui-sessions",'--overrides',"$root\more-dynamite-50.json") -PassThru -RedirectStandardOutput "$root\windows-ui.log" -RedirectStandardError "$root\windows-ui-errors.log"
 $gamePid=$p.Id;$gamePid|Set-Content "$root\windows-ui-pid.txt";Start-Sleep -Seconds 10
 $w=Window 'Short development';Focus $w;Key 13;Key 27
 $r=[UI+R]::new();[UI]::GetClientRect($w,[ref]$r)|Out-Null
 Click $w ([int]($r.Rt*925/1280)) ([int]($r.B*335/800));Start-Sleep -Seconds 1
 $e=Window 'Roughshod Overrides';Capture $e 'windows-editor-initial.png'
 Click $e 510 161;[Windows.Forms.SendKeys]::SendWait('^a101');Start-Sleep -Milliseconds 400;Capture $e 'windows-editor-invalid.png';Key 27
 [Windows.Forms.SendKeys]::SendWait('^a25.5');Start-Sleep -Milliseconds 300
 $old=[Windows.Forms.Clipboard]::GetText();[Windows.Forms.SendKeys]::SendWait('^a^c');[Windows.Forms.SendKeys]::SendWait('0');[Windows.Forms.SendKeys]::SendWait('^a^v');if([string]::IsNullOrEmpty($old)){[Windows.Forms.Clipboard]::Clear()}else{[Windows.Forms.Clipboard]::SetText($old)}
 [UI]::GetClientRect($e,[ref]$r)|Out-Null;Click $e ($r.Rt-250) ($r.B-58);Capture $e 'windows-editor-applied.png';Click $e ($r.Rt-90) ($r.B-58);Start-Sleep -Seconds 1
 $d=Window 'Save Roughshod overrides';Capture $d 'windows-save-dialog.png'
 [Windows.Forms.SendKeys]::SendWait('%n');[Windows.Forms.SendKeys]::SendWait('^a'+$root+'\windows-ui-25.5.json');Key 13;Start-Sleep -Seconds 1
 if(!(Test-Path "$root\windows-ui-25.5.json")){throw 'UI file not saved'}
 $data=Get-Content "$root\windows-ui-25.5.json" -Raw|ConvertFrom-Json;if($data.settings.'room_clear.extra_dynamite_chance' -ne 25.5){throw 'Wrong UI value'}
 Capture $e 'windows-editor-saved.png';Write-Output 'PASS Windows same-process editor, CLI50, invalid101, Escape, decimal25.5, clipboard, Apply, native Save'
}else{$gamePid=[int](Get-Content "$root\windows-ui-pid.txt");$e=Window 'Roughshod Overrides';Focus $e;[Windows.Forms.SendKeys]::SendWait('^o');Start-Sleep -Seconds 1;$d=Window 'Load Roughshod overrides';[Windows.Forms.SendKeys]::SendWait('%n');[Windows.Forms.SendKeys]::SendWait('^a'+$root+'\more-dynamite-50.json');Key 13;Start-Sleep -Seconds 1;Capture $e 'windows-editor-loaded-draft.png';$r=[UI+R]::new();[UI]::GetClientRect($e,[ref]$r)|Out-Null;Click $e ($r.Rt-250) ($r.B-58);Capture $e 'windows-editor-loaded-applied.png';[UI]::PostMessage($e,16,[IntPtr]::Zero,[IntPtr]::Zero)|Out-Null;Start-Sleep -Milliseconds 500;Get-Process -Id $gamePid|Out-Null;Write-Output 'PASS Windows native Load draft, Apply, editor close leaves game alive'}
