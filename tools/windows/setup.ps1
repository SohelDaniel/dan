# Prepare a Windows machine to build Dan: MSYS2 with clang (its CLANG64 environment), raylib 6.0, Node and the
# WebView2 SDK.
# Run once, as an administrator; run again and it only fetches what is missing. Everything goes under C:\dan
# and C:\msys64. Each download is checked against the SHA-256 its publisher gives.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
$deps = 'C:\dan\deps'
New-Item -ItemType Directory -Force $deps, 'C:\dan\src' | Out-Null

function Fetch($url, $file, $sha) {
  if (-not (Test-Path $file)) {
    Write-Output "fetching $url"
    curl.exe -fsSL --retry 3 -o "$file.part" $url
    if ($LASTEXITCODE -ne 0) { throw "could not fetch $url" }
    Move-Item -Force "$file.part" $file
  }
  $got = (Get-FileHash $file -Algorithm SHA256).Hash.ToLower()
  if ($got -ne $sha) { Remove-Item $file; throw "$file is not the file its publisher signed for ($got)" }
}
function Msys($line) {
  $env:MSYSTEM = 'CLANG64'; $env:CHERE_INVOKING = '1'
  & C:\msys64\usr\bin\bash.exe -lc $line
  if ($LASTEXITCODE -ne 0) { throw "msys2: $line" }
}

# MSYS2: bash, make and pacman; its CLANG64 environment has clang, lld and libc++, the Mac's compiler family
if (-not (Test-Path C:\msys64\usr\bin\bash.exe)) {
  $sfx = "$deps\msys2-base-x86_64-20261120.sfx.exe"
  Fetch 'https://github.com/msys2/msys2-installer/releases/download/2026-11-20/msys2-base-x86_64-20261120.sfx.exe' $sfx `
        '4f6dadfdb2c9be5fc1938e30b635cb72bb4344c35e8b6fd225bc3250fcab5897'
  & $sfx -y -oC:\ | Out-Null
  Msys ' '                          # the first start sets it up
  Msys 'pacman --noconfirm -Syuu'   # its own core first,
  Msys 'pacman --noconfirm -Syuu'   # then everything else
}
# curl-winssl: libcurl over Windows' own TLS, so the voice's calls trust what Windows trusts and carry no certificates
Msys 'pacman --noconfirm -S --needed make unzip diffutils mingw-w64-clang-x86_64-clang mingw-w64-clang-x86_64-lld mingw-w64-clang-x86_64-libc++ mingw-w64-clang-x86_64-compiler-rt mingw-w64-clang-x86_64-llvm-tools mingw-w64-clang-x86_64-pkgconf mingw-w64-clang-x86_64-curl-winssl'

# raylib 6.0, the version the Mac app is built with: raylib's own build for 64-bit Windows
if (-not (Test-Path "$deps\raylib\lib\libraylib.a")) {
  $zip = "$deps\raylib-6.0_win64_mingw-w64.zip"
  Fetch 'https://github.com/raysan5/raylib/releases/download/6.0/raylib-6.0_win64_mingw-w64.zip' $zip `
        '69688e025812c8132634c609c30938eda4a3fa14d63c4031108873a4d797e2d3'
  Expand-Archive -Force $zip $deps
  if (Test-Path "$deps\raylib") { Remove-Item -Recurse -Force "$deps\raylib" }
  Rename-Item "$deps\raylib-6.0_win64_mingw-w64" 'raylib'
}

# Node 24.23.0, the version the Mac app carries: the server, the typesetter and the tests
if (-not (Test-Path "$deps\node\node.exe")) {
  $zip = "$deps\node-v24.23.0-win-x64.zip"
  Fetch 'https://nodejs.org/dist/v24.23.0/node-v24.23.0-win-x64.zip' $zip `
        '7f8cb5585b380e593928948c25f94dedea987f5f5a8d51fbbf3b2a1511cc8772'
  Expand-Archive -Force $zip $deps
  if (Test-Path "$deps\node") { Remove-Item -Recurse -Force "$deps\node" }
  Rename-Item "$deps\node-v24.23.0-win-x64" 'node'
}

# The WebView2 SDK 1.0.4370.26, Microsoft's own (a NuGet package, which is a zip): the header and the loader the
# app's window is built with (app/shell_win.cpp). The web view itself is part of Windows 11.
if (-not (Test-Path "$deps\webview2\build\native\include\WebView2.h")) {
  $zip = "$deps\microsoft.web.webview2.1.0.4370.26.zip"
  Fetch 'https://api.nuget.org/v3-flatcontainer/microsoft.web.webview2/1.0.4370.26/microsoft.web.webview2.1.0.4370.26.nupkg' $zip `
        '1c0dacac84b70109b3fd42f90c53a0ba942abc3a87590d7a4e0ccd86e4a06cf4'
  if (Test-Path "$deps\webview2") { Remove-Item -Recurse -Force "$deps\webview2" }
  Expand-Archive -Force $zip "$deps\webview2"
}

Msys 'clang++ --version | head -1; make --version | head -1; /c/dan/deps/node/node.exe --version'
Write-Output 'ready'
