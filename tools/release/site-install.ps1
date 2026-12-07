# The file behind Dan's install line for Windows (https://danielsohel.com/dan/install.ps1, a copy of this in the
# website's repository). It fetches the installer of the newest release and runs it, so the website never changes
# when Dan does: a release is published on GitHub and this line installs it.
#
#   irm https://danielsohel.com/dan/install.ps1 | iex
#
# With options:  & ([scriptblock]::Create((irm https://danielsohel.com/dan/install.ps1))) -Check
#
# It never says `exit`: pasted into PowerShell, that would close the window.
param([switch]$Force, [switch]$Check, [switch]$NoOpen, [switch]$Remove)

$danReleases = if ($env:DAN_RELEASES) { $env:DAN_RELEASES } else { 'https://github.com/SohelDaniel/dan/releases' }
$danInstaller = ''
try {
  [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12
  $danInstaller = (New-Object Net.WebClient).DownloadString("$danReleases/latest/download/install.ps1")
} catch {}
if (-not $danInstaller) {
  [Console]::Error.WriteLine("`nDan: the installer could not be downloaded. Check the connection and paste the line again.`nNothing on this PC was changed. More help: https://danielsohel.com/dan")
} elseif ($danInstaller -notmatch '(?m)^function Install-Dan \{' -or $danInstaller.TrimEnd() -notmatch 'exit \$danInstalled \}[^\n]*$') {
  [Console]::Error.WriteLine("`nDan: what came back is not the installer. Try again in a minute.`nNothing on this PC was changed. More help: https://danielsohel.com/dan")
} else {
  & ([scriptblock]::Create($danInstaller)) -Force:$Force -Check:$Check -NoOpen:$NoOpen -Remove:$Remove @args
}
