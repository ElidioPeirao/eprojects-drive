# EPROJECTS DRIVE 1.0.17

## Trocar um indicador pelo cartao
Segure o nome, valor ou unidade do cartao por dois segundos, sem arrastar. A tela de sensores abre em modo Trocar indicador. Escolha o sensor e toque Aplicar. Voltar descarta a escolha. O item atual fica identificado como ATUAL; outros ja presentes no painel ficam EM USO e nao podem ser repetidos. Sensores sem suporte confirmado na ECU ficam apagados e bloqueados.
A troca conserva o numero de cartoes, a posicao exata, os outros indicadores e a pagina atual. A selecao e a ordem sao salvas no perfil em uso; no Painel livre, sao salvas como configuracao livre. A disponibilidade e conferida novamente ao aplicar.
Toque curto continua abrindo Atual/Maximo/Minimo/Media. Arraste continua trocando as paginas. As leituras OBD continuam durante a escolha. Escolher uma opcao nao muda a leitura nem grava ate Aplicar.

## Instalacao
Atualize somente o firmware do ESP32. A IHM 1.0.14 ja instalada permanece igual; nao e necessario compilar nem reenviar o Nextion.
Extraia TODO o ZIP. Execute GRAVAR_UNIDADE.cmd (COM6 por padrao), ou abra firmware/NextionBluetooth/NextionBluetooth.ino no Arduino IDE mantendo todos os .h/.cpp juntos. Os tres binarios compilados estao em instalacao/principal. A copia HMI/TFT 1.0.14 foi incluida apenas como referencia compativel.
Nao apague toda a flash nem use merged.bin, para preservar perfis, pareamentos e historicos.

## Funcoes anteriores preservadas
Estatisticas por indicador da conexao atual, com bancos real e simulado separados, leitura continua e zerar com confirmacao. As correcoes de digitos, decimais, sensores indisponiveis e retorno/reconexao ao painel da 1.0.15 foram mantidas. O estilo atual foi preservado.

## Validacao
Firmware compilado com Arduino CLI / esp32 core 3.3.2 / Huge APP. Dezessete programas de regressao aprovados. Novo teste: 70.200 substituicoes, com verificacao de ordem, perfil, duplicatas e suporte. Seletor e aplicar/cancelar reais executados em C++: 384 linhas, paginas e estados online/offline. Testados limiar de 2.000 ms, arraste, disparo unico, rollover, liberacao do dedo e protecao para exigir um novo toque na selecao.
Os testes do painel e do popup foram repetidos e aprovados. Nenhum upload no aparelho foi feito nesta revisao; falta validar o toque longo fisicamente no Nextion.

## Escolher a porta para liberar a atualizacao da IHM
LIBERAR_ENVIO.cmd agora lista as portas e pergunta qual usar quando aberto sem argumentos. Informe a porta USB do aparelho, por exemplo COM7. Tambem aceita LIBERAR_ENVIO.cmd -Porta COM7 ou LIBERAR_ENVIO.cmd COM7. Se a porta nao estiver conectada, informa isso antes de pedir a senha.
O novo controlador precisa estar com o firmware DRIVE gravado antes dessa liberacao. No Nextion Editor, selecione a mesma COM e 115200. Feche Monitor Serial e outras janelas de Upload antes de liberar. Se montou o teste de loopback, retire os jumpers EN-GND e RX0-TX0, com a alimentacao desligada, antes de gravar ou usar o aparelho.
