param([Parameter(Mandatory=$true)][string]$Port)
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$tool=Join-Path $PSScriptRoot 'esptool.exe'
if(!(Test-Path -LiteralPath $tool)){throw 'esptool.exe nao encontrado no pacote.'}
$bins=Join-Path $root 'instalacao'
$checks=Get-Content -LiteralPath (Join-Path $root 'SHA256SUMS.json') -Raw | ConvertFrom-Json
foreach($entry in $checks){
 $file=Join-Path $root $entry.path
 if(!(Test-Path -LiteralPath $file) -or (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() -ne $entry.sha256){throw ('Arquivo ausente/alterado: '+$entry.path)}
}
Write-Host 'Instalacao inicial Wi-Fi/SD: ESP32 classico, 4 MB, DIO/40 MHz.'
Write-Host 'Nao desconecte durante esta instalacao inicial. Feche Studio/Monitor Serial.'
Write-Host 'NVS, SPIFFS e a IHM nao serao apagados por este comando.'
& $tool --chip esp32 --port $Port --baud 115200 write-flash --flash-mode dio --flash-freq 40m --flash-size 4MB 0x1000 (Join-Path $bins 'bootloader.bin') 0x8000 (Join-Path $bins 'partitions.bin') 0xe000 (Join-Path $bins 'otadata-inicial.bin') 0x10000 (Join-Path $bins 'recovery.bin') 0x150000 (Join-Path $bins 'firmware.bin')
if($LASTEXITCODE -ne 0){throw 'Instalacao nao concluida; consulte o erro acima. Nao prossiga.'}
Write-Host 'Controlador instalado. O primeiro boot abre o atualizador de recuperacao.'
