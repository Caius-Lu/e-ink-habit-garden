$ErrorActionPreference = 'Stop'
$windowsDir = if ($env:WINDIR) { $env:WINDIR } elseif ($env:SystemRoot) { $env:SystemRoot } else { 'C:\Windows' }
$csc = Join-Path $windowsDir 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path $csc)) { $csc = Join-Path $windowsDir 'Microsoft.NET\Framework\v4.0.30319\csc.exe' }
if (-not (Test-Path $csc)) { throw 'Windows C# compiler was not found.' }

# Keep local builds separate from the executable distributed with the repository.
$outDir = Join-Path $PSScriptRoot 'bin'
New-Item -ItemType Directory -Path $outDir -Force | Out-Null
$client = Join-Path $PSScriptRoot 'DeviceClient.cs'
$appExe = Join-Path $outDir 'InkGarden.exe'
$testExe = Join-Path $outDir 'DeviceClientTests.exe'

& $csc /nologo /target:winexe /optimize+ /codepage:65001 `
  /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Net.Http.dll `
  /r:System.Web.Extensions.dll "/out:$appExe" $client (Join-Path $PSScriptRoot 'InkGardenApp.cs')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $csc /nologo /optimize+ /codepage:65001 /r:System.Net.Http.dll `
  /r:System.Web.Extensions.dll "/out:$testExe" $client (Join-Path $PSScriptRoot 'DeviceClientTests.cs')
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& $testExe
exit $LASTEXITCODE
