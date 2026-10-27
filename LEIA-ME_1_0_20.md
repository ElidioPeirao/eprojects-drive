# EPROJECTS DRIVE 1.0.20 - KM e datas identificadas

Firmware compilado para ESP32 classico, compativel com a IHM 1.0.14. Atualize SOMENTE o controlador: os arquivos HMI/TFT e o estilo atual foram preservados. Manual completo: output/pdf/Manual_EPROJECTS_DRIVE_1_0_20.pdf (31 paginas, indice clicavel).

## Novidades

- Diagnostico > KM: consulta os totais 01A6 e 22F4A6 (CAN), separando as distancias 0131 (desde limpeza) e 0121 (com MIL). Cada linha preserva ECU e servico de origem. Totais e parciais ficam em grupos distintos. Zero so aparece como valor recebido. Consulta cancelavel e com restauracao da leitura anterior; nao altera a quilometragem da ECU nem o odometro manual da agenda.
- A consulta alcanca as ECUs que responderem a esses servicos pelo canal atual. NAO implementa varredura OEM universal de painel, ABS, airbag, cambio ou todos os modulos do carro. Quando nao houver resposta, informa a ausencia de dados pelos servicos consultados, sem concluir que o carro nao armazena o valor em outro protocolo.
- Diferencas de leitura sao informacoes para conferencia, nao prova automatica de adulteracao. Dois servicos da mesma ECU nao equivalem a dois modulos independentes.
- Freeze Frame passou a ter quatro paginas. A quarta mostra a origem das datas, Visto pelo DRIVE e KM do evento quando a ECU responder ao pedido Mode 02 A6 da falha/ECU corretas. Nunca usa o odometro atual como KM do evento.
- Visto pelo DRIVE usa a data manual confirmada em Manutencao > Veiculo > Data atual. Associa a primeira observacao com data valida ao codigo/ECU na sessao, sem inventar uma data para o periodo em que o aparelho estava desligado. Confirme a data a cada partida; ela nao e um RTC independente.
- A data/hora ORIGINAL da falha por decodificacoes OEM ainda NAO foi implementada. O protocolo generico da tela nao fornece esse campo universalmente; a interface identifica Sem dado generico. Visto pelo DRIVE nao deve ser interpretado como Ocorrido em.
- DTCs, Freeze Frame, KM e observacoes de data continuam em RAM por sessao. Trocar/desligar a conexao ou entrar/sair do teste descarta essas copias; nao foi criado um arquivo permanente de laudos.
- Modo Teste inclui quilometragens ilustrativas e registros de falha. Nao envia esses valores ao carro nem mistura as respostas reais com a simulacao.

## Instalar

Extraia TODO o pacote. Execute GRAVAR_UNIDADE.cmd COM7 com a porta real do aparelho; o utilitario depende do Arduino CLI configurado neste ambiente. Alternativa: abra firmware/NextionBluetooth/NextionBluetooth.ino no Arduino IDE mantendo TODOS os .h e .cpp juntos. ESP32 Dev Module classico, core Espressif 3.3.2, Huge APP (3MB No OTA). Binarios em instalacao/principal.
Nao apague toda a flash nem use merged.bin em unidades existentes para preservar perfis/historicos. Nao e necessario reenviar a IHM 1.0.14. LIBERAR_ENVIO aceita o numero atual da COM; mantenha Monitor Serial fechado durante upload.

## Preservado

Painel adaptativo, perfis, estatisticas, troca por toque longo, Racing e shift lights, leituras, recuo de sensores sem dados, Freeze Frame, limpeza geral confirmada, alertas, aparencia, viagens, economia, manutencao, central e monitor. Pressao de oleo real permanece dependente de PID OEM ainda nao implementado; catalogo/modo teste nao significam suporte real. Limpeza individual de DTC, Wi-Fi/OTA e cartao externo nao foram adicionados.

## Validacao

20 programas C aprovados. Leitores reais e UIs de KM/Freeze Frame executados em C++ com transporte simulado, incluindo CAN 11/29 e legado, fontes/zeros/decimais, respostas ausentes, cancelamento, timeout, estado anterior e isolamento de simulacao. Fonte, unidade e classificacao total/parcial verificadas. Datas sao confirmadas por ECU/codigo/sessao; nao retroagem ao evento. Regressao de painel, popup, perfis e substituicao repetida. Manual renderizado e revisado; 31 paginas com limites de texto e indice/links verificados. Hashes e correspondencia dos fontes compilados conferidos.

Nenhum upload nem teste no veiculo foi feito nesta entrega. Compatibilidade fisica e desempenho especifico em cada carro/adaptador permanecem pendentes. Nao ha garantia de ausencia de bugs ou de leitura de todos os modulos.
