$ErrorActionPreference = 'Stop'
$moduleVersion = '0.2.12'
$expectedSha256 = '09698897ce19b92f1043a2e322cfcf0b1fe823e0b576971b178a65244fb0af9d'
$archiveUrl = 'https://github.com/namazso/PawnIO.Modules/releases/download/0.2.12/release_0_2_12.zip'
$archivePath = Join-Path $env:TEMP "PawnIO.Modules-$moduleVersion.zip"
$extractPath = Join-Path $env:TEMP "PawnIO.Modules-$moduleVersion-$PID"
$moduleDirectory = Join-Path $PSScriptRoot 'modules'
$moduleDestination = Join-Path $moduleDirectory 'SmbusI801.bin'
Write-Host "Downloading the signed PawnIO Intel SMBus module $moduleVersion..."
Invoke-WebRequest -Uri $archiveUrl -OutFile $archivePath -UseBasicParsing
$actualSha256 = (Get-FileHash -LiteralPath $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualSha256 -ne $expectedSha256) { throw "PawnIO module archive hash mismatch. Expected $expectedSha256, got $actualSha256." }
Expand-Archive -LiteralPath $archivePath -DestinationPath $extractPath -Force
$moduleFile = Get-ChildItem -LiteralPath $extractPath -Filter 'SmbusI801.bin' -File -Recurse | Select-Object -First 1
if (!$moduleFile) { throw 'The verified PawnIO release did not contain SmbusI801.bin.' }
New-Item -ItemType Directory -Path $moduleDirectory -Force | Out-Null
Copy-Item -LiteralPath $moduleFile.FullName -Destination $moduleDestination -Force
Write-Host "Verified module installed at $moduleDestination"
