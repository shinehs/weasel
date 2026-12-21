Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
$ErrorActionPreference='Stop'
$env:BOOST_ROOT="$PWD\deps\boost_1_84_0"
$env:PLATFORM_TOOLSET='v143'
$env:VERSION_MAJOR='0';$env:VERSION_MINOR='18';$env:VERSION_PATCH='0'
$env:PRODUCT_VERSION='0.18.0.0';$env:FILE_VERSION='0.18.0.0'
$env:ATLROOT="$PWD\deps\atl\Contents\VC\Tools\MSVC\14.44.35207\atlmfc"
& $env:ComSpec /d /v:on /c 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul && set "INCLUDE=%ATLROOT%\include;F:\Weasel\build\rc;!INCLUDE!" && set "LIB=%ATLROOT%\lib\x64;!LIB!" && msbuild.exe weasel.sln "/t:WeaselServer;WeaselTSF;WeaselDeployer" /p:UseEnv=true /p:Configuration=Release /p:Platform=x64 /p:WindowsTargetPlatformVersion=10.0 /m:3 /v:minimal /nologo > build\server-build.log 2>&1'
$code=$LASTEXITCODE
Select-String -Path build\server-build.log -Pattern 'error |fatal|vcxproj ->|LINK :' | Select-Object -First 16 | ForEach-Object Line
if($code){exit $code}
$ErrorActionPreference='Stop'
$env:BOOST_ROOT="$PWD\deps\boost_1_84_0"
$env:PLATFORM_TOOLSET='v143'
$env:VERSION_MAJOR='0';$env:VERSION_MINOR='18';$env:VERSION_PATCH='0'
$env:PRODUCT_VERSION='0.18.0.0';$env:FILE_VERSION='0.18.0.0'
$env:ATLROOT="$PWD\deps\atl\Contents\VC\Tools\MSVC\14.44.35207\atlmfc"
& $env:ComSpec /d /v:on /c 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" >nul && set "INCLUDE=%ATLROOT%\include;F:\Weasel\build\rc;!INCLUDE!" && set "LIB=%ATLROOT%\lib\x86;!LIB!" && msbuild.exe weasel.sln "/t:WeaselTSF" /p:UseEnv=true /p:Configuration=Release /p:Platform=Win32 /p:WindowsTargetPlatformVersion=10.0 /m:3 /v:minimal /nologo > build\build32.log 2>&1'
$code=$LASTEXITCODE
Select-String -Path build\build32.log -Pattern 'error |fatal|vcxproj ->|LINK :' | Select-Object -First 16 | ForEach-Object Line
exit $code
