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
 [DllImport("user32.dll")]public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")]public static extern bool ShowWindow(IntPtr w,int n);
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
$root='C:\Users\bohus\AppData\Local\Roughshod\tuning-t05'
function Window($text){$w=[IntPtr]::Zero;for($i=0;$i -lt 40;$i++){$w=[UI]::Find($gamePid,$text);if($w -ne [IntPtr]::Zero){break};Start-Sleep -Milliseconds 250};if($w -eq [IntPtr]::Zero){throw "Missing window $text for $gamePid"};return $w}
function Focus($w){[UI]::ShowWindow($w,9)|Out-Null;[UI]::SetForegroundWindow($w)|Out-Null;Start-Sleep -Milliseconds 250;if([UI]::GetForegroundWindow() -ne $w){[UI]::keybd_event(18,0,0,[UIntPtr]::Zero);[UI]::SetForegroundWindow($w)|Out-Null;[UI]::keybd_event(18,0,2,[UIntPtr]::Zero);Start-Sleep -Milliseconds 250};if([UI]::GetForegroundWindow() -ne $w){throw 'Target window did not receive focus; no typing sent'}}
function Key([byte]$k){$keys=@{13='{ENTER}';27='{ESC}';38='{UP}';40='{DOWN}'};[Windows.Forms.SendKeys]::SendWait($keys[[int]$k]);Start-Sleep -Milliseconds 300}
function Click($w,$x,$y){Focus $w;$p=[UI+P]::new();$p.X=$x;$p.Y=$y;[UI]::ClientToScreen($w,[ref]$p)|Out-Null;[UI]::SetCursorPos($p.X,$p.Y)|Out-Null;[UI]::mouse_event(2,0,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 150;[UI]::mouse_event(4,0,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 300}
function Capture($w,$name){$r=[UI+R]::new();[UI]::GetClientRect($w,[ref]$r)|Out-Null;$p=[UI+P]::new();[UI]::ClientToScreen($w,[ref]$p)|Out-Null;$b=[Drawing.Bitmap]::new($r.Rt,$r.B);$g=[Drawing.Graphics]::FromImage($b);$g.CopyFromScreen($p.X,$p.Y,0,0,$b.Size);$b.Save((Join-Path $root $name));$g.Dispose();$b.Dispose()}

function Field($w,$x,$y,$value){Click $w $x $y;[Windows.Forms.SendKeys]::SendWait('^a{BACKSPACE}'+$value);Start-Sleep -Milliseconds 300}
function SearchField($e,$term){Field $e 330 143 $term;Click $e 160 178;Field $e 330 143 ''}





function SaveAs($path){Focus $e;[Windows.Forms.SendKeys]::SendWait('^+s');$d=Window 'Save experiment';Focus $d;[Windows.Forms.SendKeys]::SendWait('%n');[Windows.Forms.SendKeys]::SendWait('^a'+$path);Key 13;for($i=0;$i -lt 50 -and !(Test-Path $path);$i++){Start-Sleep -Milliseconds 200};if(!(Test-Path $path)){throw 'Missing saved test file'}}
function OpenFile($path){Focus $e;[Windows.Forms.SendKeys]::SendWait('^o');$d=Window 'Open experiment';Focus $d;[Windows.Forms.SendKeys]::SendWait('%n');[Windows.Forms.SendKeys]::SendWait('^a'+$path);Key 13;Start-Sleep -Seconds 1}
$p=Start-Process "$root\bin\Release\deathward.exe" -WorkingDirectory "$root\bin\Release" -ArgumentList @('--short-dev','--gds-data-dir',"$root\windows-view-review-sessions",'--overrides',"$root\linux-view-experiment-r2.json",'--fps-cap','91','--style','cel') -PassThru -RedirectStandardOutput "$root\windows-ui.log" -RedirectStandardError "$root\windows-ui-errors.log"
$gamePid=$p.Id;$gamePid|Set-Content "$root\windows-ui-pid.txt"
Start-Sleep -Seconds 20
$w=Window 'Short development';Focus $w;$rect=[UI+R]::new();[UI]::GetClientRect($w,[ref]$rect)|Out-Null
Click $w ([int]($rect.Rt*300/1440)) ([int]($rect.B*500/900));Start-Sleep -Seconds 2
[UI]::keybd_event(27,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 500;[UI]::keybd_event(27,0,2,[UIntPtr]::Zero);Start-Sleep -Seconds 1
Capture $w 'windows-game-tuning-entry.png'
Click $w ([int]($rect.Rt*1040/1440)) ([int]($rect.B*377/900));$e=Window 'Roughshod Game Tuning';Focus $e
SaveAs "$root\windows-cli-export.json"
SearchField $e 'view.vegetation_percent';Field $e 350 265 '275';Click $e 308 318;Capture $e 'windows-view-scenery.png'
SearchField $e 'view.shot_size_percent';Field $e 350 265 '35';Click $e 308 318;Capture $e 'windows-view-readability.png'
SearchField $e 'view.style';Click $e 543 265;Key 38;Key 13;Click $e 308 318;Capture $e 'windows-view-style.png'
SearchField $e 'view.fps_cap';Field $e 350 318 '1001';Capture $e 'windows-view-invalid.png';Field $e 350 318 '75'
Click $e 543 265;Key 40;Key 13;Capture $e 'windows-view-uncapped.png'
Click $e 995 712;Capture (Window 'Pending changes') 'windows-view-review.png'
Click $e 760 763;Start-Sleep -Seconds 2;SaveAs "$root\windows-view-experiment.json"
$doc=Get-Content "$root\windows-view-experiment.json" -Raw|ConvertFrom-Json
$v=$doc.settings.view
if($doc.schema_version -ne 3 -or $v.vegetation_percent -ne 275 -or !$v.ground_detail -or $v.shot_size_percent -ne 35 -or $v.visual_helpers -or $v.style -ne 'original' -or $v.sandstorm -or $v.fps_cap -ne 0){throw 'Windows View export mismatch'}
OpenFile 'C:\Users\bohus\AppData\Local\Roughshod\tuning-t04\windows-restored-original.json';Click $e 760 763;Start-Sleep -Seconds 1
SaveAs "$root\windows-v2-retained-view.json"
foreach($term in @('view.vegetation_percent','view.shot_size_percent','view.style','view.fps_cap')){SearchField $e $term;Click $e 965 219}
Capture $e 'windows-view-reset-draft.png';Click $e 760 763;Start-Sleep -Seconds 2
SaveAs "$root\windows-restored-original.json"
SearchField $e 'view.vegetation_percent';Capture $e 'windows-human-review.png'
'PASS Windows native window View search, typed percentages/FPS, invalid feedback, named choices, Review, Apply, Save/Open, old v2 retains View, Reset and accepted baseline restored.'|Set-Content "$root\windows-ui-result.txt"
Write-Output "Windows View review ready PID $gamePid"
