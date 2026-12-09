# The install-or-update line for Windows (install.ps1, and the website's file that fetches it:
# tools/release/site-install.ps1), over a made-up release in a scratch folder: a first install, the line pasted
# again, an update, a download that is not the release, a new app that does not start, a Dan that is open, a PC
# it cannot run on, and which file it asks for so that first installs and updates are counted apart (the release
# served on this machine by tests/release-server.mjs, which writes each request down). Nothing is asked of the
# network, nothing is opened, and nothing outside the scratch folder is touched (the learner's folder,
# %LOCALAPPDATA%, is in it too). The app in the release is a stand-in (tests/install-standin.c, built here with clang).
#   powershell -NoProfile -ExecutionPolicy Bypass -File tests/install.ps1        (make test runs it on Windows)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$box = Join-Path ([IO.Path]::GetTempPath()) ('dan-install-test.' + [IO.Path]::GetRandomFileName())
$rel = "$box\releases"; $apps = "$box\Programs"; $local = "$box\AppData"
New-Item -ItemType Directory -Force "$local\Dan", $apps, "$box\elsewhere" | Out-Null
Set-Content "$local\Dan\kept.txt" 'a lesson'
Set-Location "$box\elsewhere"
$failed = 0
function Check($name, $ok, $got) { if ($ok) { Write-Output "ok   $name" } else { Write-Output "FAIL $name  $got"; $script:failed++ } }

# the stand-in for Dan.exe: a Windows program with no console, as the real one is
$standin = "$box\standin.exe"
& clang -O1 -mwindows -o $standin "$root\tests\install-standin.c" 2>&1 | Out-Null
if (-not (Test-Path $standin)) { Write-Output 'FAIL the stand-in for Dan.exe could not be built (clang is not on the PATH?)'; exit 1 }
$tar = "$env:SystemRoot\System32\tar.exe"
$cmd = "$env:SystemRoot\System32\cmd.exe"; $shell = "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe" # by their places: a bash on the PATH has a cmd of its own
$as = @{ Arch = 'AMD64'; Windows = '10.0.26100'; WebView = '155.0.0.0' } # the PC each run is told it is on

# A release as GitHub lays it out: latest/download/{latest-windows.txt,install.ps1} and download/vX/Dan-X-windows-x64.zip.
# $kind: 'broken' makes an app that does not say its version, 'wrongsum' a list whose checksum is not the file's,
# 'uncounted' a release without the two files an installer asks for one of (a release from before them).
function Publish($v, $kind = 'good') {
  $stage = "$box\stage"; $file = "Dan-$v-windows-x64.zip"
  if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
  New-Item -ItemType Directory -Force "$stage\Dan\home\chat", "$stage\Dan\bin", "$rel\latest\download", "$rel\download\v$v" | Out-Null
  Copy-Item $standin "$stage\Dan\Dan.exe"; Copy-Item $standin "$stage\Dan\bin\node.exe" # what the app starts for its server
  Set-Content "$stage\Dan\says.txt" $(if ($kind -eq 'broken') { 'nothing' } else { $v })
  Set-Content "$stage\Dan\home\VERSION" $v; Set-Content "$stage\Dan\home\chat\server.mjs" '// the server'
  if (Test-Path "$rel\download\v$v\$file") { Remove-Item "$rel\download\v$v\$file" }
  & $tar -a -cf "$rel\download\v$v\$file" -C $stage Dan
  $sha = (Get-FileHash "$rel\download\v$v\$file" -Algorithm SHA256).Hash.ToLower()
  if ($kind -eq 'wrongsum') { $sha = 'a' * 64 }
  $lines = "version=$v", 'date=2026-12-10', 'min_windows=10.0.17763', 'arch=x64', "file=$file", "sha256=$sha", "size=$((Get-Item "$rel\download\v$v\$file").Length)", "notes=What changed in $v."
  [IO.File]::WriteAllLines("$rel\latest\download\latest-windows.txt", $lines)
  Copy-Item "$root\install.ps1" "$rel\latest\download\install.ps1" -Force
  if ($kind -ne 'uncounted') { Set-Content "$rel\download\v$v\first-install-windows.txt" 'one line'; Set-Content "$rel\download\v$v\update-windows.txt" 'one line' }
}
function Told { # the surroundings every run is given: where the releases are, where the app goes, which PC this is
  $env:DAN_RELEASES = 'file:///' + ($rel -replace '\\', '/'); $env:DAN_APP_DIR = $apps; $env:DAN_NO_OPEN = '1'
  $env:DAN_ARCH = $as.Arch; $env:DAN_WINDOWS = $as.Windows; $env:DAN_WEBVIEW = $as.WebView; $env:LOCALAPPDATA = $local
}
function Run { # the installer as a file, with these options: what it said, and (in $code) how it ended
  Told
  $out = & $cmd /c "$shell -NoProfile -ExecutionPolicy Bypass -File `"$root\install.ps1`" $args 2>&1" | Out-String
  $script:code = $LASTEXITCODE
  $out
}
function Pasted($line) { # a line as it is pasted into PowerShell, then one more to see the window is still there
  Told
  $env:DAN_SITE = "$root\tools\release\site-install.ps1"
  $out = & $cmd /c "$shell -NoProfile -ExecutionPolicy Bypass -Command `"$line; 'still here'`" 2>&1" | Out-String
  $script:code = $LASTEXITCODE
  $out
}
function Here { if (Test-Path "$apps\Dan\home\VERSION") { Get-Content "$apps\Dan\home\VERSION" -TotalCount 1 } else { '' } }
function Clean { @(Get-ChildItem $apps -Force | Where-Object { $_.Name -ne 'Dan' }).Count -eq 0 } # no lock, no half-placed copy
# A mark left in the app's folder: there as long as that very folder is. (When a folder was made says nothing:
# Windows gives a folder renamed into a name that was just freed the old one's time.)
function Mark { Set-Content "$apps\Dan\mark.txt" 'this very folder' }
function Marked { Test-Path "$apps\Dan\mark.txt" }

# ---- a first install
Publish 1.0.0
$out = Run
Check 'a first install puts the app in place' ($code -eq 0 -and (Here) -eq '1.0.0') $out
Check 'and says what comes next: Claude Code, the sign-in, how to update' ($out -match 'Dan 1\.0\.0 is installed' -and $out -match 'paste the same line again') $out
Check 'nothing is left beside the app' (Clean) (Get-ChildItem $apps -Force | Out-String)

# ---- the line pasted again: nothing to do, and nothing done
Mark
$out = Run
Check 'pasted again, it says this is the newest and changes nothing' ($code -eq 0 -and $out -match 'already the newest' -and (Marked)) $out
$out = Run -Check
Check '-Check says which Dan is here' ($out -match 'Dan 1\.0\.0 is in .* newest version') $out
$out = Run -Force
Check '-Force installs it again' ($code -eq 0 -and (Here) -eq '1.0.0' -and -not (Marked)) $out

# ---- an update
Publish 1.1.0
$out = Run -Check
Check '-Check says a newer one is out, with what changed, and changes nothing' ($out -match 'Version 1\.1\.0 is out: What changed in 1\.1\.0' -and (Here) -eq '1.0.0') $out
Set-Content "$apps\Dan\home\left-in-the-old-app.txt" "the learner's own"
$out = Run
Check 'an older Dan is updated, and told what changed' ($code -eq 0 -and (Here) -eq '1.1.0' -and $out -match 'Dan is updated: 1\.0\.0 to 1\.1\.0\. What changed in 1\.1\.0') $out
Check 'the old version is gone, whole' (-not (Test-Path "$apps\Dan\home\left-in-the-old-app.txt") -and (Clean)) (Get-ChildItem $apps -Force | Out-String)
Check "the learner's own folder was not touched" ((Get-Content "$local\Dan\kept.txt") -eq 'a lesson' -and @(Get-ChildItem "$local\Dan" -Force).Count -eq 1)
$out = Run; Check 'ten digits beat nine: 1.1.0 is not newer than itself' ($out -match 'already the newest') $out
Publish 1.10.0; $out = Run; Check 'an update across 1.9 to 1.10' ((Here) -eq '1.10.0') $out
Publish 1.9.0; $out = Run; Check 'a Dan newer than the release is left alone' ((Here) -eq '1.10.0' -and $out -match 'newer than the newest release') $out

# ---- what must not get in
Publish 2.0.0 wrongsum
$out = Run
Check 'a download whose checksum is wrong is refused, and the Dan here stays' ($code -ne 0 -and (Here) -eq '1.10.0' -and $out -match 'checksum is wrong' -and $out -match 'Nothing on this PC was changed' -and (Clean)) $out
Publish 2.0.0 broken
$out = Run
Check 'a new Dan that does not start is refused, and the Dan here stays' ($code -ne 0 -and (Here) -eq '1.10.0' -and $out -match 'does not start on this PC' -and (Clean)) $out
Check 'the Dan that stayed still starts' ((& "$apps\Dan\Dan.exe" --version | Out-String).Trim() -eq '1.10.0')
Publish 2.0.0; Set-Content "$rel\latest\download\latest-windows.txt" '<html><body>Not Found</body></html>'
$out = Run
Check 'a page that is not the list of releases: it stops, in words' ($code -ne 0 -and $out -match 'list of releases could not be read' -and (Here) -eq '1.10.0') $out
Publish 2.0.0; (Get-Content "$rel\latest\download\latest-windows.txt") -replace '^file=.*', 'file=..\..\evil.zip' | Set-Content "$rel\latest\download\latest-windows.txt"
$out = Run
Check 'a file name that is a path is refused' ($code -ne 0 -and $out -match 'could not be read') $out
Remove-Item -Recurse -Force "$rel\latest"
$out = Run
Check 'no list at all (no network): it stops, in words' ($code -ne 0 -and $out -match 'could not be reached') $out

# ---- a PC it cannot run on is told so before anything is downloaded
Publish 2.0.0
$as.Arch = 'x86'; $out = Run
Check '32-bit Windows is told it needs 64-bit' ($code -ne 0 -and $out -match 'needs 64-bit Windows' -and (Here) -eq '1.10.0') $out
$as.Arch = 'ARM64'; $as.Windows = '10.0.19045'; $out = Run
Check 'an Arm PC with Windows 10 is told it needs Windows 11' ($code -ne 0 -and $out -match 'Arm chip Dan needs Windows 11' -and (Here) -eq '1.10.0') $out
$as.Windows = '10.0.26100'; $out = Run -Check
Check 'an Arm PC with Windows 11 is offered the release' ($out -match 'Version 2\.0\.0 is out') $out
$as.Arch = 'AMD64'; $as.Windows = '10.0.14393'; $out = Run
Check 'a Windows that is too old is told which it needs' ($code -ne 0 -and $out -match 'needs Windows 10 \(version 1809\) or later\. This PC has Windows 10\.0\.14393' -and (Here) -eq '1.10.0') $out
$as.Windows = '10.0.17763'; $as.WebView = 'none'; $out = Run
Check 'exactly the oldest Windows is enough; without the part that draws its window it is told where to get it' ($code -ne 0 -and $out -match 'WebView2 Runtime' -and $out -match 'Nothing on this PC was changed' -and (Here) -eq '1.10.0') $out
$as.Windows = '10.0.26100'; $as.WebView = '155.0.0.0'
$out = Run -Nonsense
Check 'an option nobody knows is refused, and named' ($code -ne 0 -and $out -match 'no option -Nonsense' -and (Here) -eq '1.10.0') $out
$out = Pasted '& ([scriptblock]::Create((Get-Content -Raw $env:DAN_SITE))) -Nonsense'
Check "through the website's line too" ($out -match 'no option -Nonsense' -and $out -match 'still here' -and (Here) -eq '1.10.0') $out

# ---- a Dan that is open is closed first, as a click on its window's X would, and replaced
$open = Start-Process "$apps\Dan\Dan.exe" -ArgumentList '--stay' -PassThru
Start-Sleep -Milliseconds 700
$out = Run
Check 'an open Dan is closed and updated' ($code -eq 0 -and (Here) -eq '2.0.0' -and $out -match 'Dan is open: closing it' -and $open.HasExited) $out
Publish 2.0.1
$open = Start-Process "$apps\Dan\Dan.exe" -ArgumentList '--stay', 'hard' -PassThru
Start-Sleep -Milliseconds 700
$out = Run
Check 'one that does not listen is ended, and updated' ($code -eq 0 -and (Here) -eq '2.0.1' -and $open.HasExited) $out
# What an open Dan started (its Node) lives a moment longer than it, and Windows renames no folder a program runs from
Publish 2.0.2
$open = Start-Process "$apps\Dan\Dan.exe" -ArgumentList '--stay', 'child' -PassThru
Start-Sleep -Milliseconds 700
$out = Run
Check 'what an open Dan had started is waited for too, and then it is updated' ($code -eq 0 -and (Here) -eq '2.0.2' -and $open.HasExited -and (Clean)) $out

# ---- a Dan that is there but does not start is replaced, even by the same version
Set-Content "$apps\Dan\Dan.exe" ''
$out = Run
Check 'a Dan that does not start is put right' ($code -eq 0 -and (& "$apps\Dan\Dan.exe" --version | Out-String).Trim() -eq '2.0.2' -and $out -match 'does not start: putting version 2\.0\.2') $out

# ---- an install that was cut off left things behind: the next one clears them, and a dead one's lock does not block
New-Item -ItemType Directory -Force "$apps\.Dan.new.999", "$apps\.Dan.old.999", "$apps\.Dan.installing" | Out-Null; Set-Content "$apps\.Dan.installing\pid" '999999'
Publish 2.1.0; $out = Run
Check 'what a cut-off install left is cleared, and its lock does not block' ($code -eq 0 -and (Here) -eq '2.1.0' -and (Clean)) "$out $(Get-ChildItem $apps -Force | Out-String)"
New-Item -ItemType Directory -Force "$apps\.Dan.installing" | Out-Null; Set-Content "$apps\.Dan.installing\pid" $PID
Publish 2.2.0; $out = Run
Check 'an install that is running is not run over' ($code -ne 0 -and $out -match 'another install of Dan is running' -and (Here) -eq '2.1.0' -and (Test-Path "$apps\.Dan.installing")) $out
Remove-Item -Recurse -Force "$apps\.Dan.installing"

# ---- the website's line: it fetches the release's installer and runs it, and the window it was pasted in stays
$out = Pasted 'Get-Content -Raw $env:DAN_SITE | iex'
Check "the website's line installs the newest release, and PowerShell's window stays open" ((Here) -eq '2.2.0' -and $out -match 'Dan is updated: 2\.1\.0 to 2\.2\.0' -and $out -match 'still here') $out
$out = Pasted '& ([scriptblock]::Create((Get-Content -Raw $env:DAN_SITE))) -Check'
Check 'with an option, as the page writes it' ($out -match 'Dan 2\.2\.0 is in .* newest version' -and $out -match 'still here') $out
Publish 2.3.0 wrongsum
$out = Pasted 'Get-Content -Raw $env:DAN_SITE | iex'
Check 'a refusal leaves the window open too' ($out -match 'checksum is wrong' -and $out -match 'still here' -and (Here) -eq '2.2.0') $out
Set-Content "$rel\latest\download\install.ps1" ((Get-Content -Raw "$root\install.ps1").Substring(0, 300))
$out = Pasted 'Get-Content -Raw $env:DAN_SITE | iex'
Check 'an installer cut short is not run' ($out -match 'not the installer' -and $out -match 'still here') $out

# ---- an address of its own for the releases (whoever tries a release before it is out): said, with the way back
function Bare { # the installer told of no address, as a friend runs it, and the network closed to it: a proxy nobody is at
  Told
  Remove-Item Env:DAN_RELEASES; $env:HTTPS_PROXY = 'http://127.0.0.1:9'
  $out = & $cmd /c "$shell -NoProfile -ExecutionPolicy Bypass -File `"$root\install.ps1`" $args 2>&1" | Out-String
  $script:code = $LASTEXITCODE
  Remove-Item Env:HTTPS_PROXY
  $out
}
Publish 2.3.0
$out = Run -Check
Check 'told to look somewhere other than GitHub, it says where, and how to look on GitHub again' ($out -match 'Looking for releases in file:///\S+, not on GitHub' -and $out -match 'Remove-Item Env:DAN_RELEASES' -and $out -match 'Version 2\.3\.0 is out') $out
$out = Bare -Check
Check 'with no such address it says nothing of where it looks' ($code -ne 0 -and $out -match 'could not be reached' -and $out -notmatch 'Looking for releases') $out

# ---- a first install and an update are counted apart: each asks for a file of the release that the other does not
# (GitHub counts how often each file is fetched; here the release is served on this machine and each request written down)
$apps2 = "$box\Programs2"; New-Item -ItemType Directory -Force $apps2 | Out-Null
$askedLog = "$box\asked.log"; Set-Content $askedLog ''
$server = Start-Process node -ArgumentList "`"$root\tests\release-server.mjs`"", "`"$rel`"", "`"$askedLog`"", "`"$box\port`"" -PassThru -WindowStyle Hidden
for ($i = 0; $i -lt 150 -and -not (Test-Path "$box\port"); $i++) { Start-Sleep -Milliseconds 100 }
$at = 'http://127.0.0.1:' + $(if (Test-Path "$box\port") { Get-Content "$box\port" -TotalCount 1 } else { '0' })
function Served { # the installer over the release as it is served, into a folder of its own
  Told
  $env:DAN_RELEASES = $at; $env:DAN_APP_DIR = $apps2
  Set-Content $askedLog ''
  $out = & $cmd /c "$shell -NoProfile -ExecutionPolicy Bypass -File `"$root\install.ps1`" $args 2>&1" | Out-String
  $script:code = $LASTEXITCODE
  $out
}
function Asked { @(Get-Content $askedLog | Where-Object { $_ -match '/(first-install|update)-windows\.txt$' }) -join ' ' } # the counting files asked for in the last run
function Here2 { if (Test-Path "$apps2\Dan\home\VERSION") { Get-Content "$apps2\Dan\home\VERSION" -TotalCount 1 } else { '' } }
Publish 3.0.0; $out = Served
Check "a first install asks for the release's first-install file, once, and for no other" ($code -eq 0 -and (Here2) -eq '3.0.0' -and (Asked) -eq 'GET /download/v3.0.0/first-install-windows.txt') "$out | $(Asked)"
Check 'and says nothing of it' ($out -notmatch 'count|first-install') $out
$out = Served; Check 'pasted again with nothing to do, it asks for neither' ($out -match 'already the newest' -and (Asked) -eq '') "$out | $(Asked)"
$out = Served -Check; Check '-Check asks for neither' ((Asked) -eq '') (Asked)
Publish 3.1.0; $began = Get-Date; $out = Served; $usual = ((Get-Date) - $began).TotalSeconds
Check 'an update asks for the update file of the version it brought' ($code -eq 0 -and (Here2) -eq '3.1.0' -and (Asked) -eq 'GET /download/v3.1.0/update-windows.txt') "$out | $(Asked)"
$out = Served -Force; Check 'the same version put in again over a Dan that was here is an update too' ((Asked) -eq 'GET /download/v3.1.0/update-windows.txt') (Asked)
Publish 3.2.0 wrongsum; $out = Served
Check 'a download that is refused is not counted' ($code -ne 0 -and (Here2) -eq '3.1.0' -and (Asked) -eq '') "$out | $(Asked)"
Publish 3.2.0; $env:DAN_NO_COUNT = '1'; $out = Served; Remove-Item Env:DAN_NO_COUNT
Check 'DAN_NO_COUNT leaves the request out, and the update is made all the same' ($code -eq 0 -and (Here2) -eq '3.2.0' -and (Asked) -eq '') "$out | $(Asked)"
Publish 3.3.0 uncounted; $out = Served
Check 'a release that has no such file: the update is made, and nothing is said' ($code -eq 0 -and (Here2) -eq '3.3.0' -and $out -match 'Dan is updated: 3\.2\.0 to 3\.3\.0' -and ($out -replace 'Looking for releases in[^\r\n]*', '') -notmatch 'curl|404|Not Found|error') $out
Set-Content "$apps2\Dan\Dan.exe" ''; $out = Served
Check 'a Dan that did not start and is put right was here before: an update' ((Asked) -eq 'GET /download/v3.3.0/update-windows.txt') "$out | $(Asked)"
Publish 3.4.0; Set-Content "$rel\hold" ''; $began = Get-Date; $out = Served; $took = ((Get-Date) - $began).TotalSeconds; Remove-Item "$rel\hold"
Check 'a count that is never answered holds the update up a few seconds at most, and does not fail it' ($code -eq 0 -and (Here2) -eq '3.4.0' -and $took -le $usual + 9) "$([int]$took) s against the usual $([int]$usual) | $out"
if ($server -and -not $server.HasExited) { Stop-Process -Id $server.Id -Force -ErrorAction SilentlyContinue }

# ---- taking it off
Publish 2.3.0
$out = Run -Remove
Check '-Remove takes the app off and leaves the lessons' ($code -eq 0 -and -not (Test-Path "$apps\Dan") -and $out -match 'Dan is off this PC' -and (Get-Content "$local\Dan\kept.txt") -eq 'a lesson') $out
$out = Run -Remove
Check 'and says so when there is none' ($code -eq 0 -and $out -match 'Dan is not on this PC') $out

# ---- how the two are written
$installer = Get-Content -Raw "$root\install.ps1"; $site = Get-Content -Raw "$root\tools\release\site-install.ps1"
Check 'the installer is one function called at its end (a download cut short runs nothing)' ($installer -match '(?m)^function Install-Dan \{' -and $installer.TrimEnd() -match 'exit \$danInstalled \}[^\n]*$')
$exits = { param($text) @([regex]::Matches($text, '(?m)^[^#''"\n]*\bexit\b')).Count } # the word as a statement: not in a comment, not in quoted text
Check 'neither says exit where it was pasted (the installer once, and only when run as a file)' ((& $exits $site) -eq 0 -and (& $exits $installer) -eq 1 -and $installer -match '(?m)^if \(\$PSCommandPath\) \{ exit \$danInstalled \}')
Check 'both are plain ASCII (a pasted line is read in no particular encoding)' (-not ($installer -match '[^\x00-\x7f]') -and -not ($site -match '[^\x00-\x7f]'))
Check "nothing was written to the stand-in learner's folder but what was there" (@(Get-ChildItem $local -Recurse -File -Force).Count -eq 1) (Get-ChildItem $local -Recurse -File -Force | Out-String)

Set-Location $root
Remove-Item -Recurse -Force $box -ErrorAction SilentlyContinue
if ($failed -eq 0) { Write-Output ''; Write-Output 'install: all ok' } else { Write-Output ''; Write-Output "$failed FAILED"; exit 1 }
