# EPROJECTS DRIVE 1.0.19 — Freeze Frame

Firmware compilado para ESP32 classico, compativel com a IHM 1.0.14 ja instalada. Atualize SOMENTE o ESP32. A interface atual, seus arquivos HMI/TFT e o estilo foram preservados; a tela de dados gravados usa fontes e comandos existentes.

## Como usar

1. Conecte o adaptador ao carro e abra Diagnostico.
2. Toque Ler falhas e aguarde o resultado.
3. Abra um codigo e toque Freeze Frame / dados da falha.
4. Aguarde a consulta. Proximos percorre tres paginas de cinco campos; Anterior volta. Voltar retorna ao detalhe. Cancelar encerra uma consulta em andamento. Consultar, na primeira pagina, faz uma nova leitura.

Sao dados que a ECU guardou no momento da falha, nao valores ao vivo. Os campos cobertos sao rotacao, velocidade, temperatura do motor, carga, borboleta, MAP absoluto, MAF, pressao de combustivel, pressao do rail, tensao da ECU, temperatura de admissao, STFT B1, LTFT B1, pressao atmosferica e temperatura do oleo. Cada campo depende do que foi gravado e disponibilizado pelo veiculo. --- significa nao gravado ou nao recebido; zero e apresentado somente quando recebido como medicao valida. Pressoes usam bar conforme o catalogo atual.

## Compatibilidade e limites

- Implementado o Freeze Frame OBD2 generico, servico 02, frame padrao 00. Nao inclui registros adicionais especificos de montadoras nem snapshots UDS.
- A ECU pode ter apenas um registro para uma das falhas. O sistema consulta primeiro o codigo dono do frame e confere sua origem. Se o registro pertencer a outra falha, informa qual codigo e nao apresenta seus valores como se fossem da falha selecionada.
- CAN 11/29 bits usa o endereco da ECU da lista de DTCs. Em protocolos antigos, o registro e aceito apenas quando a resposta permite identificar uma unica ECU com aquele codigo. Origens ambiguas sao recusadas.
- Usa os mapas de suporte do proprio Mode 02. Nunca completa campos ausentes usando dados ao vivo. Valores sao publicados apenas depois de conferir novamente que o registro continua pertencendo ao mesmo codigo.
- A consulta usa a tarefa de comunicacao. A interface permanece responsiva; as consultas normais de sensores cedem o canal e sao retomadas ao concluir/cancelar, se estavam ativas. Uma falha na restauracao do adaptador deixa a leitura pausada e e informada no Monitor.
- Em Modo Teste, Ler falhas cria a falha P0300 com um registro ilustrativo. A outra falha simulada permite testar ausencia de registro. Nao ha comunicacao real nem persistencia de dados simulados.
- O registro consultado fica apenas na sessao atual em RAM. Nao e um historico permanente. Nova consulta de DTCs, troca de conexao, entrada/saida do modo teste e limpeza de falhas invalidam a copia. A limpeza OBD2 pode apagar o Freeze Frame da propria ECU.
- A consulta de Freeze Frame apenas le dados e ajusta o formato do adaptador. Nao envia o comando de apagar falhas.

## Instalar

Extraia TODO o pacote. Use GRAVAR_UNIDADE.cmd com a porta correta, por exemplo GRAVAR_UNIDADE.cmd COM7. Os binarios prontos estao em instalacao/principal. Para Arduino IDE, abra firmware/NextionBluetooth/NextionBluetooth.ino mantendo todos os .h e .cpp juntos. ESP32 Dev Module classico, core Espressif 3.3.2, Huge APP (3MB No OTA).
Nao apague toda a flash nem use merged.bin em uma unidade existente; o utilitario usa os tres binarios apropriados e preserva a area de configuracoes. Nao e necessario compilar ou reenviar o Nextion nesta revisao.

Mantidas as funcoes e correcoes da 1.0.18, inclusive reconexao, diagnostico com atualizacao por mudanca, limpeza geral confirmada, recuo de sensores sem dados e catalogo de pressoes. Pressao de oleo real continua pendente de comandos OEM verificados; sua entrada de catalogo/modo teste nao equivale a suporte real. Esta revisao nao implementa limpeza individual, GitHub OTA ou cartao SD.

## Validacao

19 programas C aprovados. Parser testado com CAN 11/29 bits, resposta legada do manual ECUsim, mapas, ECU/DTC/frame incorretos, negativa, duplicatas e truncamentos. Leitor real FreezeReader.cpp executado em C++ com transporte simulado: 15 valores, dados parciais/ausentes, registro alterado, cancelamento, desligamento da leitura, desconexao e restauracao de formato/estado. UI real FreezeUi.h e consumidor real de eventos executados: tres paginas, zeros/decimais, mensagens antigas ignoradas, isolamento simulado, cancelamento/voltar, fila cheia e recuperacao sem travar a consulta. Verificacao visual: 51 retangulos sem sobreposicao; previa usa fonte aproximada da fonte compilada 0.

Tambem repetidos os testes de diagnostico/limpeza, 72.540 substituicoes, 384 linhas do seletor, seis layouts do indicador de oleo, painel (108 quadros / 373 regioes numericas) e estatisticas (160 quadros / 640 regioes numericas / 31 indicadores). Fontes compilados comparados antes do empacotamento; binarios e ZIP verificados por SHA-256.

Nenhum upload nem teste no veiculo foi feito nesta entrega. Permanecem pendentes a validacao fisica no Nextion/ECU/adaptador e a medicao de desempenho na Ranger. Testes em software nao garantem ausencia de bugs.

Referencias tecnicas: servico 02 e limites de Freeze Frame no manual Snap-on: https://www.snapon.com/DiagnosticsManuals/Help/OBDII/Content/Common/Help%20Topics/OBD/OBDII%20Service%20Modes.htm ; exemplo legado da secao 5.4 do ECUsim: https://www.scantool.net/static/documentation/ecusim/ecusim-pm.pdf
