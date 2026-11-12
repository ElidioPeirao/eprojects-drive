param([string]$Port='COM5')
$ErrorActionPreference='Stop'
$serial=$null;$secret=$null;$plain=$null;$pointer=[IntPtr]::Zero
try {
 Write-Host 'Abra Atualizacoes Wi-Fi na IHM e feche Monitor Serial/Studio.'
 $secret=Read-Host 'Cole o token GitHub (entrada oculta)' -AsSecureString
 $pointer=[Runtime.InteropServices.Marshal]::SecureStringToBSTR($secret)
 $plain=[Runtime.InteropServices.Marshal]::PtrToStringBSTR($pointer)
 if($plain.Length -lt 20 -or $plain.Length -gt 255 -or $plain -match '[\s\x00-\x1F]'){throw 'Formato do token invalido.'}
 $serial=New-Object IO.Ports.SerialPort($Port,115200,[IO.Ports.Parity]::None,8,[IO.Ports.StopBits]::One)
 $serial.DtrEnable=$false;$serial.RtsEnable=$false;$serial.WriteTimeout=3000
 $serial.Open();$serial.DiscardInBuffer();$serial.Write("OTA:STATUS`n")
 $timer=[Diagnostics.Stopwatch]::StartNew();$reply=''
 while($timer.ElapsedMilliseconds -lt 4000 -and $reply -notmatch 'OTA RECOVERY'){ $reply+=$serial.ReadExisting();Start-Sleep -Milliseconds 80 }
 if($reply -notmatch 'OTA RECOVERY'){throw 'Atualizador Wi-Fi nao respondeu. Abra-o na IHM; confira a COM.'}
 $serial.Write('OTA:TOKEN:'+$plain+"`n");$plain=$null;$reply='';$timer.Restart()
 while($timer.ElapsedMilliseconds -lt 5000 -and $reply -notmatch 'OTA TOKEN SALVO'){ $reply+=$serial.ReadExisting();Start-Sleep -Milliseconds 80 }
 if($reply -notmatch 'OTA TOKEN SALVO'){throw 'O aparelho nao confirmou o cadastro.'}
 Write-Host 'Token salvo no ESP32. O valor nao foi gravado em arquivo ou log.'
} catch { Write-Error $_.Exception.Message }
finally {
 if($serial){if($serial.IsOpen){$serial.Close()};$serial.Dispose()}
 if($pointer -ne [IntPtr]::Zero){[Runtime.InteropServices.Marshal]::ZeroFreeBSTR($pointer)}
 if($secret){$secret.Dispose()};$plain=$null
}
