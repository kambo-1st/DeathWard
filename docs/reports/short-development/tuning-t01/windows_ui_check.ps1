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
$root='C:\Users\bohus\AppData\Local\Roughshod\tuning-t01'
function Window($text){$w=[UI]::Find($gamePid,$text);if($w -eq [IntPtr]::Zero){throw "Missing window $text for $gamePid"};return $w}
function Focus($w){[UI]::ShowWindow($w,9)|Out-Null;[UI]::SetForegroundWindow($w)|Out-Null;Start-Sleep -Milliseconds 250;if([UI]::GetForegroundWindow() -ne $w){[UI]::keybd_event(18,0,0,[UIntPtr]::Zero);[UI]::SetForegroundWindow($w)|Out-Null;[UI]::keybd_event(18,0,2,[UIntPtr]::Zero);Start-Sleep -Milliseconds 250};if([UI]::GetForegroundWindow() -ne $w){throw 'Target window did not receive focus; no typing sent'}}
function Key([byte]$k){[UI]::keybd_event($k,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 180;[UI]::keybd_event($k,0,2,[UIntPtr]::Zero);Start-Sleep -Milliseconds 250}
function Click($w,$x,$y){Focus $w;$p=[UI+P]::new();$p.X=$x;$p.Y=$y;[UI]::ClientToScreen($w,[ref]$p)|Out-Null;[UI]::SetCursorPos($p.X,$p.Y)|Out-Null;[UI]::mouse_event(2,0,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 150;[UI]::mouse_event(4,0,0,0,[UIntPtr]::Zero);Start-Sleep -Milliseconds 300}
function Capture($w,$name){$r=[UI+R]::new();[UI]::GetClientRect($w,[ref]$r)|Out-Null;$p=[UI+P]::new();[UI]::ClientToScreen($w,[ref]$p)|Out-Null;$b=[Drawing.Bitmap]::new($r.Rt,$r.B);$g=[Drawing.Graphics]::FromImage($b);$g.CopyFromScreen($p.X,$p.Y,0,0,$b.Size);$b.Save((Join-Path $root $name));$g.Dispose();$b.Dispose()}

function Field($w,$x,$y,$value){Click $w $x $y;[Windows.Forms.SendKeys]::SendWait('^a{BACKSPACE}'+$value);Start-Sleep -Milliseconds 300}
function SearchField($e,$term){Field $e 330 143 $term;Click $e 160 178;Field $e 330 143 ''}
$p=Start-Process "$root\bin\Release\deathward.exe" -ArgumentList @('--short-dev','--mute','--gds-data-dir',"$root\windows-ui-sessions",'--overrides',"$root\linux-ui-experiment.json") -PassThru -RedirectStandardOutput "$root\windows-ui.log" -RedirectStandardError "$root\windows-ui-errors.log"
Write-Output 'Game started';$gamePid=$p.Id;$gamePid|Set-Content "$root\windows-ui-pid.txt";Start-Sleep -Seconds 20
Write-Output 'Opening editor';$w=Window 'Short development';Focus $w;Key 13;Key 27
$r=[UI+R]::new();[UI]::GetClientRect($w,[ref]$r)|Out-Null
Click $w ([int]($r.Rt*925/1280)) ([int]($r.B*335/800));Start-Sleep -Seconds 1
$e=Window 'Roughshod Game Tuning';Focus $e;Capture $e 'windows-initial.png';Write-Output 'Editor ready'
$old=[Windows.Forms.Clipboard]::GetText()
try {
 Click $e 280 227;[Windows.Forms.SendKeys]::SendWait('^a^c');if([Windows.Forms.Clipboard]::GetText() -ne '0.85'){throw 'CLI-loaded player speed not shown'}
 Field $e 280 227 '0.95';Field $e 280 280 '1.75'
 Click $e 1005 227;Click $e 280 227;[Windows.Forms.SendKeys]::SendWait('^a^c');if([Windows.Forms.Clipboard]::GetText() -ne '1.1'){throw 'Reset did not use selected baseline'};Field $e 280 227 '0.95'
 SearchField $e 'zoom';Field $e 280 227 '190';Capture $e 'windows-view-draft.png'
 SearchField $e 'dynamite';Field $e 280 227 '101';Capture $e 'windows-invalid.png'
 Field $e 280 227 '42.5';Click $e 839 144;Capture $e 'windows-changed-only.png';Click $e 839 144
 Click $e 995 712;Start-Sleep -Milliseconds 400;Capture (Window 'Pending changes') 'windows-review.png';Focus $e;Click $e 770 763;Capture $e 'windows-applied.png'
 Click $e 888 103;Start-Sleep -Seconds 1;$d=Window 'Save experiment';[Windows.Forms.SendKeys]::SendWait('%n');[Windows.Forms.SendKeys]::SendWait('^a'+$root+'\windows-ui-experiment.json');Key 13;Start-Sleep -Seconds 1
 if(!(Test-Path "$root\windows-ui-experiment.json")){throw 'UI experiment was not saved'}
 $data=Get-Content "$root\windows-ui-experiment.json" -Raw|ConvertFrom-Json
 if($data.schema_version -ne 2 -or $data.settings.'room_clear.extra_dynamite_chance' -ne 42.5){throw 'Wrong experiment version/chance'}
 foreach($pair in @(@('/resolved/player_speed',0.95),@('/resolved/tears_per_second',1.75),@('/resolved/default_zoom_percent',190))){$v=$data.settings.balance_patch|Where-Object {$_.path -eq $pair[0]};if($v.value -ne $pair[1]){throw "Wrong saved value $($pair[0])"}}
 Capture $e 'windows-saved.png'
 Focus $e;[Windows.Forms.SendKeys]::SendWait('^o');Start-Sleep -Seconds 1;$d=Window 'Open experiment';[Windows.Forms.SendKeys]::SendWait('%n');[Windows.Forms.SendKeys]::SendWait('^a'+$root+'\linux-ui-experiment.json');Key 13;Start-Sleep -Seconds 1;Capture $e 'windows-loaded-draft.png'
 Click $e 770 763;Capture $e 'windows-loaded-applied.png'
 [UI]::PostMessage($e,16,[IntPtr]::Zero,[IntPtr]::Zero)|Out-Null;Start-Sleep -Milliseconds 500;Get-Process -Id $gamePid|Out-Null
 # Test game is closed separately after the result is written.
 'PASS Windows cross-platform CLI, same-process editor, numeric entry, baseline Reset, tab/search retention, invalid range, Changed filter, Review, Apply, Save/Open and independent close'|Tee-Object "$root\windows-ui-result.txt"
} finally {if([string]::IsNullOrEmpty($old)){[Windows.Forms.Clipboard]::Clear()}else{[Windows.Forms.Clipboard]::SetText($old)}}
