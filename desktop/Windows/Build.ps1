param([switch]$ExternalArt)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (!(Test-Path -LiteralPath $compiler)) { throw 'Requires .NET Framework 4.8 and Windows x64.' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$source = (Resolve-Path '..\Stadi').Path
$outPath = Join-Path $PSScriptRoot 'build'
$null = New-Item -ItemType Directory -Force -Path $outPath
$data = Join-Path $outPath 'Resources.zip'
if (Test-Path $data) { Remove-Item -LiteralPath $data }
$zip = [IO.Compression.ZipFile]::Open($data, 'Create')
try {
  foreach ($leaf in 'Stadi.m','Lines.h','Facts.h','Features.h','Art/Idle.png','Art/Acts.png','Art/Run.png','Art/Leap.png','Art/Feeling.png','Art/Stride.png','Art/Home.png','Art/Hats.png') {
    if ($ExternalArt -and $leaf.StartsWith("Art/")) {
      $null = New-Item -ItemType Directory -Force -Path "$outPath\Art"
      Copy-Item (Join-Path $source $leaf) "$outPath\Art"
      continue
    }
    $null = [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, (Join-Path $source $leaf), "Stadi/$leaf")
  }
} finally { $zip.Dispose() }
$exe = Join-Path $outPath 'Stadi.exe'
& $compiler /nologo /target:winexe /platform:x64 /optimize+ /codepage:65001 /win32icon:Stadi.ico /reference:System.dll /reference:System.Core.dll /reference:System.Drawing.dll /reference:System.Windows.Forms.dll /reference:System.IO.Compression.dll "/resource:$data,Stadi.zip" "/out:$exe" Stadi.cs
if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
$test = Start-Process -FilePath $exe -ArgumentList '--check' -PassThru -Wait
if ($test.ExitCode -ne 0) { throw 'Resource check failed.' }
$items = @($exe,'Start.txt')
if ($ExternalArt) { $items += "$outPath\Art" }
Compress-Archive -Path $items -DestinationPath "$outPath\Stadi_Windows_x64.zip" -Force
Write-Host "Built $exe"
