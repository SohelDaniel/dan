# Dan for Windows: install it, or bring the one on this PC up to date. The same line does both, in PowerShell:
#
#   irm https://danielsohel.com/dan/install.ps1 | iex
#
# It asks which release is the newest (latest-windows.txt among the project's releases on GitHub) and compares it
# with the Dan on this PC. Only when there is something to do does it download the app, check it against the
# release's checksum, start it once to see that it runs here, and put it in the old one's place. Lessons,
# settings and the voice key are not in the app (they are in %LOCALAPPDATA%\Dan) and are never touched. Nothing
# asks for an administrator, and until the new app has been checked nothing on this PC is changed.
#
# When the app is in place it asks GitHub for one more file of the release, a different one after a first install
# than after an update: GitHub counts how often each file is fetched, and that is all that tells the two apart.
# The file holds one line and nothing about this PC is sent. $env:DAN_NO_COUNT = '1' leaves the request out.
#
#   -Force     install the newest release even when this PC already has it
#   -Check     say which Dan is here and which is the newest, and change nothing
#   -NoOpen    do not open Dan afterwards
#   -Remove    take Dan off this PC (the app and its Start menu entry; lessons and settings stay)
#
# With options:  & ([scriptblock]::Create((irm https://danielsohel.com/dan/install.ps1))) -Check
#
# For tests: DAN_RELEASES (where the releases are, a file:/// folder laid out as GitHub's), DAN_APP_DIR (the folder
# the app's folder goes in: a release tried there is not counted), DAN_ARCH, DAN_WINDOWS and DAN_WEBVIEW (this PC's,
# as the test wants them; DAN_WEBVIEW=none is a PC without the WebView2 Runtime), DAN_NO_OPEN=1.
#
# Written for the PowerShell every Windows has (5.1). The whole of it is one function called on the last line, so
# a download cut short runs nothing; and it never says `exit` when it was pasted, which would close the window.
param([switch]$Force, [switch]$Check, [switch]$NoOpen, [switch]$Remove)

function Install-Dan {
  param([switch]$Force, [switch]$Check, [switch]$NoOpen, [switch]$Remove)
  $ErrorActionPreference = 'Stop'
  $ProgressPreference = 'SilentlyContinue'
  $github = 'https://github.com/SohelDaniel/dan/releases'
  $releases = if ($env:DAN_RELEASES) { $env:DAN_RELEASES } else { $github }
  $page = 'https://danielsohel.com/dan'
  $line = 'irm https://danielsohel.com/dan/install.ps1 | iex'
  $state = @{ Work = ''; Lock = ''; Dest = ''; Old = ''; New = ''; Changed = $false }

  function Say($text) { Write-Host $text }
  # three numbers of a version ("10.0.19045" is 10 0 19045), and whether $a is newer than $b
  function Parts($v) { $n = @($v -split '\.' | ForEach-Object { [int64]$_ }); while ($n.Count -lt 3) { $n += 0 }; , $n }
  function Newer($a, $b) {
    $x = Parts $a; $y = Parts $b
    for ($i = 0; $i -lt 3; $i++) { if ($x[$i] -gt $y[$i]) { return $true }; if ($x[$i] -lt $y[$i]) { return $false } }
    $false
  }
  $curl = Join-Path $env:SystemRoot 'System32\curl.exe'
  $tar = Join-Path $env:SystemRoot 'System32\tar.exe'
  function Fetch($url, $to, [switch]$Shown) { # true when the whole file arrived; -Shown: with a bar, for the long one
    $bar = if ($Shown -and -not [Console]::IsErrorRedirected) { '--progress-bar' } else { '--silent' }
    & $curl --fail --location $bar --retry 3 --retry-delay 2 --connect-timeout 20 -o $to $url | Out-Null
    $LASTEXITCODE -eq 0
  }
  # One request for a file that holds nothing, named for what was just done ('first-install' or 'update').
  # Nothing waits long on it and nothing fails by it. A release tried somewhere else than its real place is not
  # counted; a made-up one (DAN_RELEASES) is asked for its own file, which is how the tests see this.
  function Counted($version, $what) {
    if ($env:DAN_NO_COUNT -or ($env:DAN_APP_DIR -and $releases -eq $github)) { return }
    try { & $curl --silent --location --connect-timeout 4 --max-time 5 -o NUL "$releases/download/v$version/$what-windows.txt" | Out-Null } catch { }
  }
  # which Dan a folder holds ('' when it holds none that can be read), and whether it starts
  function VersionOf($folder) {
    $f = Join-Path $folder 'home\VERSION'
    if (Test-Path -LiteralPath $f) { $v = (Get-Content -LiteralPath $f -TotalCount 1); if ($v -match '^\d+\.\d+\.\d+$') { return $v } }
    ''
  }
  # Asked from the top of the disk, not from where PowerShell stands. What Windows says when it refuses to run
  # the program at all is kept: it is the reason.
  function Starts($folder, $version) {
    $exe = Join-Path $folder 'Dan.exe'
    if (-not (Test-Path -LiteralPath $exe)) { return $false }
    Push-Location (Join-Path $env:SystemDrive '\')
    try { $said = (& $exe --version | Out-String).Trim() } catch { $script:refused = $_.Exception.Message; $said = '' } finally { Pop-Location }
    $said -eq $version
  }
  # Everything that runs out of this very folder: Dan, and the Node it starts for its server and its formulas,
  # which lives a moment longer than it. Windows renames no folder a program is running from.
  function Running($folder) {
    $under = $folder.TrimEnd('\') + '\'
    @(Get-Process -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($under, [StringComparison]::OrdinalIgnoreCase) })
  }
  function Gone($folder, $seconds) {
    for ($i = 0; $i -lt $seconds * 4; $i++) { if ((Running $folder).Count -eq 0) { return $true }; Start-Sleep -Milliseconds 250 }
    $false
  }
  # Ask it to close as a click on its window's X would (it stops its server and saves the chat on the way), and
  # only then insist.
  function Quit($folder) {
    $open = Running $folder
    if ($open.Count -eq 0) { return $true }
    $open | ForEach-Object { try { [void]$_.CloseMainWindow() } catch {} }
    if (Gone $folder 10) { return $true }
    Running $folder | Stop-Process -Force -ErrorAction SilentlyContinue
    Gone $folder 5
  }
  # A folder is renamed when nothing in it is held open any more: a virus scanner reads what was just unpacked
  # for a moment, so it is asked for a few seconds.
  function Renamed($from, $name) {
    for ($i = 0; $i -lt 20; $i++) {
      try { Rename-Item -LiteralPath $from -NewName $name -ErrorAction Stop; return $true } catch { Start-Sleep -Milliseconds 250 }
    }
    $false
  }
  # Dan's entry among the user's programs in the Start menu ('' on a PC that has no such folder)
  $programs = [Environment]::GetFolderPath('Programs')
  $menu = if ($programs) { Join-Path $programs 'Dan.lnk' } else { '' }
  # On the way out, however that is: the old app goes back if the new one did not take its place, and what was
  # downloaded or half put in place is cleared away.
  function Tidy {
    if ($state.Old -and (Test-Path -LiteralPath $state.Old)) {
      if (Test-Path -LiteralPath $state.Dest) { Remove-Item -LiteralPath $state.Old -Recurse -Force -ErrorAction SilentlyContinue }
      else { [void](Renamed $state.Old (Split-Path $state.Dest -Leaf)) }
    }
    foreach ($left in $state.New, $state.Work, $state.Lock) { if ($left -and (Test-Path -LiteralPath $left)) { Remove-Item -LiteralPath $left -Recurse -Force -ErrorAction SilentlyContinue } }
  }

  try {
    if ($env:DAN_NO_OPEN) { $NoOpen = $true }

    # ---- can this PC run it at all?
    if ($PSVersionTable.PSVersion.Major -lt 5) { throw 'this PowerShell is too old. Dan needs Windows 10 or 11.' }
    if (-not (Test-Path $curl) -or -not (Test-Path $tar)) { throw 'this PC has no curl or tar, which Windows has had since 2018. Dan needs Windows 10 (version 1809 or later) or Windows 11.' }
    $arch = if ($env:DAN_ARCH) { $env:DAN_ARCH } elseif ($env:PROCESSOR_ARCHITEW6432) { $env:PROCESSOR_ARCHITEW6432 } else { $env:PROCESSOR_ARCHITECTURE }
    $windows = if ($env:DAN_WINDOWS) { $env:DAN_WINDOWS } else { $v = [Environment]::OSVersion.Version; "$($v.Major).$($v.Minor).$($v.Build)" }

    # ---- where is Dan, or where does it go?
    $dir = if ($env:DAN_APP_DIR) { $env:DAN_APP_DIR } else { Join-Path $env:LOCALAPPDATA 'Programs' }
    $state.Dest = Join-Path $dir 'Dan'
    $dest = $state.Dest
    $have = if (Test-Path -LiteralPath $dest) { VersionOf $dest } else { '' }

    if ($Remove) {
      if (-not (Test-Path -LiteralPath $dest)) { Say "Dan is not on this PC (nothing in $dir)."; return 0 }
      if ((Running $dest).Count -gt 0) { Say 'Dan is open: closing it.'; if (-not (Quit $dest)) { throw 'the Dan that is open could not be closed. Close it yourself and paste the line again.' } }
      Remove-Item -LiteralPath $dest -Recurse -Force
      $state.Changed = $true
      if (-not $env:DAN_APP_DIR -and $menu -and (Test-Path -LiteralPath $menu)) { Remove-Item -LiteralPath $menu -Force }
      Say "Dan is off this PC. Your lessons and settings are still in $(Join-Path $env:LOCALAPPDATA 'Dan'): delete that folder too if you want them gone."
      return 0
    }

    # ---- which release is the newest?
    # Whoever tries a release before it is out points DAN_RELEASES at it, and a PowerShell window keeps that until
    # it is closed: the next paste there would answer for those releases, and nothing would say so.
    if ($releases -ne $github) {
      Say "Looking for releases in $releases, not on GitHub (DAN_RELEASES is set)."
      Say 'To look on GitHub again:  Remove-Item Env:DAN_RELEASES'
    }
    $state.Work = Join-Path ([IO.Path]::GetTempPath()) ('dan-install.' + [IO.Path]::GetRandomFileName())
    New-Item -ItemType Directory -Force $state.Work | Out-Null
    $work = $state.Work
    if (-not (Fetch "$releases/latest/download/latest-windows.txt" (Join-Path $work 'latest.txt'))) {
      throw 'the list of releases could not be reached. Check the connection and paste the line again.'
    }
    $m = @{}
    foreach ($l in (Get-Content -LiteralPath (Join-Path $work 'latest.txt') -TotalCount 40 -Encoding UTF8)) { $at = $l.IndexOf('='); if ($at -gt 0) { $k = $l.Substring(0, $at).Trim(); if (-not $m.ContainsKey($k)) { $m[$k] = $l.Substring($at + 1).Trim() } } }
    $version = $m.version; $file = $m.file; $sha = $m.sha256; $size = $m.size; $minWindows = $m.min_windows; $wantArch = $m.arch; $notes = $m.notes
    if ($version -notmatch '^\d+\.\d+\.\d+$' -or $file -notmatch '^[A-Za-z0-9._-]+\.zip$' -or $sha -notmatch '^[0-9a-f]{64}$' -or $size -notmatch '^\d+$' `
        -or $minWindows -notmatch '^\d+(\.\d+){0,2}$' -or $wantArch -notmatch '^[a-z0-9_]+$') {
      throw 'the list of releases could not be read. Try again in a minute.'
    }

    # ---- is there anything to do?
    $script:refused = ''
    $doing = 'install'
    if ($have -and (Starts $dest $have)) {
      if ($have -eq $version) { $doing = 'none' } elseif (Newer $version $have) { $doing = 'update' } else { $doing = 'ahead' }
    } elseif (Test-Path -LiteralPath $dest) { $doing = 'repair' }
    $about = if ($notes) { ": $notes" } else { '' }

    if ($Check) {
      switch ($doing) {
        'none' { Say "Dan $have is in $dir. It is the newest version." }
        'update' { Say "Dan $have is in $dir. Version $version is out$about"; Say "To update:  $line" }
        'ahead' { Say "Dan $have is in $dir. It is newer than the newest release ($version)." }
        'repair' { Say "The Dan in $dir does not start. Pasting the line again puts version $version in its place:  $line" }
        'install' { Say "Dan is not on this PC yet. The newest version is $version. To install:  $line" }
      }
      return 0
    }
    if (-not $Force) {
      if ($doing -eq 'none') { Say "Dan $have is already the newest version. Nothing to do."; return 0 }
      if ($doing -eq 'ahead') { Say "The Dan on this PC ($have) is newer than the newest release ($version). Nothing to do."; return 0 }
    }

    # ---- may it be put here?
    # (a PC with an Arm chip runs this release too, on Windows 11: Windows translates it)
    $fits = ($wantArch -eq 'x64' -and ($arch -eq 'AMD64' -or ($arch -eq 'ARM64' -and (Parts $windows)[2] -ge 22000))) -or ($wantArch -eq 'arm64' -and $arch -eq 'ARM64')
    if (-not $fits) {
      if ($arch -eq 'x86') { throw 'Dan needs 64-bit Windows. This PC has 32-bit Windows.' }
      if ($arch -eq 'ARM64') { throw 'on a PC with an Arm chip Dan needs Windows 11. This one has Windows 10.' }
      throw "this release is for $wantArch PCs, and this one is $arch."
    }
    if (Newer $minWindows $windows) { throw "Dan needs Windows 10 (version 1809) or later. This PC has Windows $windows." }
    # the part of Windows that draws Dan's window. Windows 11 has it; Windows 10 has it once Edge has updated itself
    $webview = if ($env:DAN_WEBVIEW) { $env:DAN_WEBVIEW -replace '^none$', '' } else {
      $id = '{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}'
      @("HKLM:\SOFTWARE\WOW6432Node\Microsoft\EdgeUpdate\Clients\$id", "HKLM:\SOFTWARE\Microsoft\EdgeUpdate\Clients\$id", "HKCU:\Software\Microsoft\EdgeUpdate\Clients\$id") |
        ForEach-Object { (Get-ItemProperty -Path $_ -Name pv -ErrorAction SilentlyContinue).pv } | Where-Object { $_ -and $_ -ne '0.0.0.0' } | Select-Object -First 1
    }
    if (-not $webview) { throw "Dan's window is drawn by Microsoft's WebView2 Runtime, which this PC does not have yet. Install it from https://go.microsoft.com/fwlink/p/?LinkId=2124703 and paste the line again." }
    New-Item -ItemType Directory -Force $dir -ErrorAction SilentlyContinue | Out-Null
    try { $probe = Join-Path $dir ('.Dan.write.' + $PID); Set-Content -LiteralPath $probe -Value '' ; Remove-Item -LiteralPath $probe }
    catch { throw "the folder $dir cannot be written to by you. Ask whoever looks after this PC." }
    $drive = (Get-Item -LiteralPath $dir).PSDrive
    if ($drive -and $null -ne $drive.Free -and $drive.Free -lt [int64]$size * 5) { throw "there is not enough room on the disk: Dan needs about $([math]::Ceiling([int64]$size * 5 / 1MB)) MB free to install." }

    # ---- one install at a time
    $state.Lock = Join-Path $dir '.Dan.installing'
    if (Test-Path -LiteralPath $state.Lock) {
      $other = Get-Content -LiteralPath (Join-Path $state.Lock 'pid') -TotalCount 1 -ErrorAction SilentlyContinue
      if ($other -match '^\d+$' -and (Get-Process -Id $other -ErrorAction SilentlyContinue)) { $state.Lock = ''; throw 'another install of Dan is running in another window. Let it finish.' }
      Remove-Item -LiteralPath $state.Lock -Recurse -Force
    }
    New-Item -ItemType Directory $state.Lock | Out-Null
    Set-Content -LiteralPath (Join-Path $state.Lock 'pid') -Value $PID
    Get-ChildItem -LiteralPath $dir -Force -Directory | Where-Object { $_.Name -like '.Dan.new.*' -or $_.Name -like '.Dan.old.*' } | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue # what an install that was cut off left behind

    # ---- download, check, try
    switch ($doing) {
      'update' { Say "Updating Dan $have to $version." }
      'repair' { Say "The Dan in $dir does not start: putting version $version in its place." }
      default { Say "Installing Dan $version in $dir." }
    }
    $zip = Join-Path $work $file
    if (-not (Fetch "$releases/download/v$version/$file" $zip -Shown)) { throw 'the download did not finish. Check the connection and paste the line again.' }
    if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash.ToLower() -ne $sha) {
      throw 'what was downloaded is not the release (its checksum is wrong). Paste the line again; if it happens twice, tell whoever sent you Dan.'
    }
    $unpacked = Join-Path $work 'app'
    New-Item -ItemType Directory $unpacked | Out-Null
    & $tar -xf $zip -C $unpacked | Out-Null
    $fresh = Join-Path $unpacked 'Dan'
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath (Join-Path $fresh 'Dan.exe'))) { throw 'the download could not be unpacked.' }
    $script:refused = ''
    if ((VersionOf $fresh) -ne $version -or -not (Starts $fresh $version)) {
      if ($script:refused) { throw "Windows did not let the new Dan start: $($script:refused) This test version of Dan is not signed, and Smart App Control (Windows Security, App & browser control) stops such apps where it is on." }
      throw "the new Dan does not start on this PC (Windows $windows)."
    }

    # ---- put it in place: beside the old one first, then two renames, and the old one back if the second fails
    $state.New = Join-Path $dir ".Dan.new.$PID"; $state.Old = Join-Path $dir ".Dan.old.$PID"
    try { Move-Item -LiteralPath $fresh -Destination $state.New } catch { throw "the new Dan could not be copied to $dir." }
    $wasRunning = $false
    if ((Test-Path -LiteralPath $dest) -and (Running $dest).Count -gt 0) {
      $wasRunning = $true
      Say 'Dan is open: closing it.'
      if (-not (Quit $dest)) { throw 'the Dan that is open could not be closed. Close it yourself and paste the line again.' }
    }
    if ((Test-Path -LiteralPath $dest) -and -not (Renamed $dest (Split-Path $state.Old -Leaf))) { throw 'the old Dan could not be moved out of the way. Is something of it still open?' }
    if (-not (Renamed $state.New 'Dan')) { throw 'the new Dan could not be put in place. The old one is back where it was.' }
    $state.Changed = $true
    Remove-Item -LiteralPath $state.Old -Recurse -Force -ErrorAction SilentlyContinue
    # the Start menu is told of the app in its real place only: one put elsewhere for a test would be offered too
    if (-not $env:DAN_APP_DIR) {
      try {
        if (-not $menu) { throw 'no Start menu folder' }
        $entry = (New-Object -ComObject WScript.Shell).CreateShortcut($menu)
        $entry.TargetPath = Join-Path $dest 'Dan.exe'; $entry.WorkingDirectory = $dest; $entry.Description = 'Dan'; $entry.Save()
      } catch { Say "(No entry could be made in the Start menu: open Dan from $dest.)" }
    }

    # ---- what now
    Say ''
    if ($doing -eq 'update') {
      Say "Dan is updated: $have to $version.$(if ($notes) { " $notes" })"
      Say 'Your lessons and settings are as they were.'
    } else {
      Say "Dan $version is installed in $dir."
      if ((Get-Command claude -ErrorAction SilentlyContinue) -or (Test-Path (Join-Path $HOME '.local\bin\claude.exe'))) {
        Say 'Claude Code is already on this PC. If it is not signed in, Dan shows the line for that.'
      } else {
        Say 'On its first start Dan shows two lines to paste here in PowerShell: one installs Claude Code,'
        Say 'one signs you in to your Claude plan. A voice is optional; Settings in Dan has the place for its key.'
      }
      Say "To update later, paste the same line again:  $line"
    }
    if (-not $NoOpen) {
      try { Start-Process -FilePath (Join-Path $dest 'Dan.exe') -WorkingDirectory $dest; Say 'Dan is opening.' } catch { Say 'Open Dan from the Start menu.' }
    } elseif ($wasRunning) { Say 'Open Dan again when you are ready.' }
    Counted $version $(if ($doing -eq 'install') { 'first-install' } else { 'update' }) # a Dan was here before, or none was
    return 0
  } catch {
    [Console]::Error.WriteLine("`nDan: $($_.Exception.Message)")
    if (-not $state.Changed) { [Console]::Error.WriteLine("Nothing on this PC was changed. More help: $page") }
    return 1
  } finally {
    Tidy
  }
}

if ($args.Count) { # a word that is none of the four options: said, not passed over
  [Console]::Error.WriteLine("`nDan: there is no option $($args[0]). The options are -Check, -Force, -NoOpen and -Remove.`nNothing on this PC was changed.")
  $danInstalled = 1
} else { $danInstalled = @(Install-Dan -Force:$Force -Check:$Check -NoOpen:$NoOpen -Remove:$Remove)[-1] }
if ($PSCommandPath) { exit $danInstalled } # run as a file (a test): its answer is the exit code
