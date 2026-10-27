# EPROJECTS DRIVE 1.0.18

Firmware compilado, compativel com a IHM 1.0.14 ja instalada. Atualize SOMENTE o controlador. O estilo e os arquivos HMI/TFT existentes permanecem iguais. Os novos avisos e botoes usam desenhos e fontes da interface atual.

## Instalar

Extraia TODO o pacote. Execute GRAVAR_UNIDADE.cmd com a porta correta, por exemplo: GRAVAR_UNIDADE.cmd COM7. Para usar Arduino IDE, abra firmware/NextionBluetooth/NextionBluetooth.ino mantendo todos os .h e .cpp na mesma pasta. ESP32 Dev Module classico, core Espressif 3.3.2, Huge APP (3MB No OTA). Binarios prontos em instalacao/principal.
Nao apague toda a flash nem grave merged.bin em uma unidade existente: isso evita perder os perfis e historicos. GRAVAR_UNIDADE usa somente os tres binarios apropriados. Nao e necessario compilar nem enviar o Nextion nesta revisao.

## Alteracoes

- Ao ligar com um adaptador salvo e reconexao automatica habilitada, mostra Conectando ao seu OBD2. Ao conectar, abre o painel. Sem aparelho salvo, mantem a tela Bluetooth. Ao completar cinco segundos sem conexao, retorna a tela Bluetooth e cancela a tentativa automatica. A biblioteca Bluetooth pode levar mais alguns segundos para encerrar a operacao de radio; uma conexao cancelada nao deve levar de volta ao painel.
- Diagnostico atualiza textos somente quando mudam; as abas nao sao pintadas em cada resposta de sensor. Mantido o formato atual.
- Apagar falhas: novo botao na parte superior esquerda de Diagnostico. Abre confirmacao explicando os efeitos. Exige ignicao ligada, motor desligado e resposta recente da ECU com RPM e velocidade em zero. Caso nao consiga confirmar essas condicoes, bloqueia. Envia Modo 04 uma unica vez; so considera confirmado com resposta positiva da ECU e reconsulta as falhas depois. Nao repete limpeza automaticamente apos timeout. Em Modo Teste, a limpeza e apenas simulada.
- A limpeza atua na ECU, apaga codigos e dados de diagnostico e pode reiniciar os monitores de emissoes. Nao corrige o defeito; codigos permanentes dependem dos testes da ECU. Nao limpa ABS/airbag ou todos os modulos especificos da marca.
- CAN aprende a quantidade de respostas completas tambem fora do Racing. So acelera apos observar respostas estaveis e retorna ao comando normal se o adaptador rejeitar ou devolver dados incompletos. Sensores sem dados recebem recuo de 2, 5 e 15 segundos, sem retirar as consultas dos demais. Temperaturas mantem intervalo maior. Nao ha promessa de uma frequencia fixa: ECU, protocolo e adaptador continuam limitando a leitura.
- Inicializacao tolera a recusa de opcoes dispensaveis de formatacao. Comandos necessarios continuam exigidos. O monitor registra o comando recusado. Cabecalho diferencia inicio da leitura de ausencia de leitura, sem chamar todo erro de pausa.
- PRESS. COMB. (PID 010A) e PRESS. RAIL (PID 0123) continuam em bar e dependem do suporte declarado pela ECU. Nao sao a mesma pressao.
- PRESS. OLEO foi acrescentada ao catalogo e ao Modo Teste. Nao ha um PID generico de oleo implementado para todos os carros. Em modo real permanece indisponivel ate identificarmos e validarmos o PID especifico do veiculo. Nao usa a temperatura do oleo, MAP nem um valor simulado como pressao real.
- Perfis e ordem existentes sao migrados mantendo o tamanho do registro persistido e os indices antigos. Configuracoes novas podem nao ser aceitas ao voltar a um firmware anterior.

## Ranger 3.2 e ELM327 azul

As alteracoes de temporizacao ainda precisam ser testadas nas Ranger citadas (ano aproximado 2018). Sem registro de comunicacao nao e possivel atribuir a lentidao ao diesel, nem afirmar que o novo ELM327 esteja defeituoso. O DRIVE aceita Bluetooth classico SPP e BLE em modos separados. Se o Bluetooth conecta mas nao ha dados, confira no Monitor a identificacao, o primeiro comando recusado, o protocolo e a resposta da ECU. O nome/cor/versao anunciada do adaptador nao confirma a compatibilidade do seu firmware e circuito.
Referencias: https://www.elmelectronics.com/wp-content/uploads/2017/01/ELM327DS.pdf e https://www.carscanner.info/choosing-obdii-adapter/

## Validacao

18 programas C aprovados; funcoes reais clearFaults/timedRead e renderizacao do diagnostico executadas em C++ com transporte simulado; condicoes de bloqueio, respostas negativas, timeout sem reenviar Modo 04, confirmacao/cancelamento e isolamento do Modo Teste. Migracao de registros antigos, limite de cinco segundos e rollover verificados. 72.540 substituicoes; 384 linhas reais do seletor; seis layouts de pressao de oleo. Painel: 108 quadros / 373 regioes numericas. Popup: 160 quadros / 640 regioes numericas / 31 indicadores.

Nenhum upload nem teste no carro foi feito nesta entrega. A validacao fisica de toque, reconexao, limpeza e desempenho permanece pendente. Nao e uma garantia de ausencia de bugs. Esta revisao nao implementa Wi-Fi, GitHub OTA ou cartao SD.
