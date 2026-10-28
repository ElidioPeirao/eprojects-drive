param([string]$Porta='')
$ErrorActionPreference='Stop'
function Normalize-DrivePort([string]$NomePorta) {
 if([string]::IsNullOrWhiteSpace($NomePorta)){throw 'Informe a porta USB do aparelho, por exemplo COM7.'}
 $nomeNormalizado=$NomePorta.Trim().ToUpperInvariant()
 if($nomeNormalizado -notmatch '^COM[1-9][0-9]*$'){throw 'Porta invalida. Use COM seguido do numero, por exemplo COM7.'}
 return $nomeNormalizado
}
$portasDetectadas=@([System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object)
if([string]::IsNullOrWhiteSpace($Porta)){
 Write-Host 'Portas encontradas neste computador:'
 try {
  Get-CimInstance Win32_SerialPort | Sort-Object DeviceID | Format-Table DeviceID,Name -AutoSize | Out-Host
 } catch {Write-Host ($portasDetectadas -join ', ')}
 $Porta=Read-Host 'Digite a porta USB do aparelho (por exemplo COM7)'
}
$Porta=Normalize-DrivePort $Porta
if($portasDetectadas -notcontains $Porta){throw "A porta $Porta nao esta conectada. Conecte o aparelho e confira a porta no Arduino IDE."}
Write-Host "Aparelho selecionado: $Porta / 115200. Feche Upload e Monitor Serial antes de continuar."
$senhaSegura=Read-Host 'Senha para liberar a atualizacao' -AsSecureString
$memoriaSenha=[IntPtr]::Zero
$serialAtualizacao=$null
try {
 $memoriaSenha=[Runtime.InteropServices.Marshal]::SecureStringToBSTR($senhaSegura)
 $senhaTexto=[Runtime.InteropServices.Marshal]::PtrToStringBSTR($memoriaSenha)
 if($senhaTexto -notmatch '^\d{4,8}$'){throw 'A senha deve conter de 4 a 8 digitos.'}
 $serialAtualizacao=[System.IO.Ports.SerialPort]::new($Porta,115200,[System.IO.Ports.Parity]::None,8,[System.IO.Ports.StopBits]::One)
 $serialAtualizacao.DtrEnable=$false
 $serialAtualizacao.RtsEnable=$false
 $serialAtualizacao.WriteTimeout=2000
 $serialAtualizacao.Open()
 Write-Host 'Aguardando o sistema...'
 Start-Sleep -Seconds 3
 $serialAtualizacao.Write("SAIR"+[Environment]::NewLine)
 Start-Sleep -Seconds 12
 $serialAtualizacao.DiscardInBuffer()
 $serialAtualizacao.Write("PONTE:115200:$senhaTexto"+[Environment]::NewLine)
 $senhaTexto=$null
 Start-Sleep -Seconds 5
 $resposta=$serialAtualizacao.ReadExisting()
 if($resposta -match 'Bloqueado|Erro salvando'){throw 'Atualizacao nao liberada. Confira senha e tela.'}
 if($resposta -notmatch 'ENVIO AUTORIZADO (1\.0\.(10|11|12|13|14|15|16|17|18|19|20)|1\.1\.0)\b|PONTE AUTORIZADA V9\b'){throw 'O sistema nao confirmou a autorizacao. Confira a COM e a versao instalada.'}
 Write-Host 'Senha aceita. A porta sera liberada.'
 Write-Host "No Nextion Editor: Upload > $Porta > 115200 > Go."
 Write-Host 'Comece em ate 2 minutos. Aguarde o fim e confirme no display.'
} finally {
 if($serialAtualizacao){if($serialAtualizacao.IsOpen){$serialAtualizacao.Close()};$serialAtualizacao.Dispose()}
 if($memoriaSenha -ne [IntPtr]::Zero){[Runtime.InteropServices.Marshal]::ZeroFreeBSTR($memoriaSenha)}
 $senhaTexto=$null
 $senhaSegura.Dispose()
}
