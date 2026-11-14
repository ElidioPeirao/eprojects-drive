# DRIVE 3.1.9 — resposta das telas e atualização online

Controlador 3.1.9; IHM 3.0.3. Inclui fontes e compilados. Nenhuma gravação ou leitura USB foi feita nesta revisão; as janelas do computador não foram controladas.

## O que o log mostrou
O arquivo DRIVE_monitor_20261114_102048.log, capturado com a 3.1.8, mostra processamento de toque de 2 a 27 ms. As respostas medidas da Nextion foram de 22 a 116 ms, com 264 ms na primeira página. A associação ao Wi-Fi levou 3.089 ms; as três aberturas HTTPS levaram 2.429, 2.065 e 559 ms. Não há panic/brownout nessa amostra. Os resets presentes correspondem à passagem entre painel e atualizador.

Esses dados localizam a maior espera observada na rede, mas não descartam travamentos fora da captura. O tempo OTA TOQUE mede o processamento no ESP e OTA TELA mede o retorno da tela; não são uma medição completa do intervalo entre o dedo e a resposta visual.

## Alterações
- A consulta mais recente e o acesso seguinte à API podem usar a mesma conexão HTTPS, evitando repetir o handshake. Há somente um cliente ativo. Conexão ociosa é liberada no worker após 15 s, ou na próxima operação. Se o servidor fechar a conexão, uma única tentativa nova é permitida. Certificados, TLS 1.2 e a separação do token entre API e CDN continuam ativos.
- O manifesto pode ser reutilizado do cartão somente quando tamanho e SHA-256 correspondem ao arquivo informado na consulta atual autenticada ao servidor. Continua havendo uma consulta online da versão mais recente. Cache corrompido ou de outra release é recusado; falha ao salvar esse cache opcional não impede a consulta online. A transação de recuperação não é alterada pelo cache.
- A comparação deixa de ler arquivos inteiros do cartão quando o respectivo componente já corresponde ao instalado. Isso evita, por exemplo, verificar um TFT de 15 MB quando a tela não precisa mudar. Os arquivos que serão instalados continuam sendo verificados por tamanho e SHA-256.
- Durante conexão, consulta e verificação há indicação de atividade e segundos decorridos. Ao começar a receber o arquivo, volta a aparecer o percentual real. Voltar cancela operações de rede sem esperar o servidor responder; gravações críticas continuam protegidas contra cancelamento. Trocar rede permanece disponível nas etapas permitidas.
- Tocar novamente na lista enquanto a busca está em andamento não reinicia a busca. Paginar redes já encontradas não cancela a operação pendente. Buscar redes mantém a associação Wi-Fi existente.
- No painel principal, comandos de desenho excedentes passam por uma fila fixa e são enviados em partes, entre as leituras de toque. Comandos de uma página antiga são descartados ao navegar. Antes, quadros maiores que 3 KB podiam ser interrompidos e redesenhados repetidamente.
- Gráficos das gravações desenham oito colunas por passagem, mantendo todos os pontos. Entradas de toque, eventos e comandos USB têm trabalho limitado por passagem para não monopolizar o loop.
- Ao abrir a atualização Wi-Fi, o fechamento de uma gravação REC é acompanhado sem bloquear o painel. Há limite de espera e mensagem em caso de falha. O modo de ponte USB conserva os buffers e o envio de 115200 já utilizados.

## Funcionalidades e telas
Bluetooth Clássico/BLE, OBD, seleção e troca de indicadores, perfis, estatísticas, racing e histórico, diagnósticos/DTC/freeze frame/quilometragem, viagens, alertas, aparência, manutenção, gravações/gráficos, integração USB e atualização/recuperação foram preservados. O código de consulta OBD e suas fórmulas não foi alterado.

As 48 páginas da IHM foram inventariadas. HMI e TFT 3.0.3 são idênticos aos do pacote anterior, incluindo ícones, fontes, fundos e eventos. Nenhum delay/while/for foi encontrado nos eventos Nextion. A correção das 22 legendas dos botões e a composição dos 40 fundos continuam cobertas pelos testes. Não é necessário recompilar ou reenviar a IHM para receber esta revisão.

## Instalação
No DRIVE Studio, carregue Pacote_DRIVE_3_1_9.zip e selecione SOMENTE Controlador. Essa opção instala painel e recuperador; ambos foram revisados. A IHM instalada deve ser a 3.0.3.

Os fontes do Arduino e o projeto HMI também estão no pacote e no ZIP FONTES. O layout usa painel em 0x150000 e recuperador em 0x10000: o Upload padrão do Arduino IDE não equivale à instalação completa deste pacote. O tamanho máximo de 3 MB mostrado pelo compilador não é o limite de cada aplicação neste layout.

## Validação feita
43 suites de host aprovadas, além das duas compilações ESP32 DIO/40 MHz. Incluem código real extraído para testar a fila de desenho com mais de 8 KB, backpressure da UART, navegação com fila pendente, 10.000 operações de retorno circular, cancelamento com resposta atrasada, fila cheia, atualização da atividade, proteção das fases de flash, cache alterado/truncado, inspeção seletiva dos componentes, reconexão HTTPS e expiração da sessão. As regressões das funcionalidades anteriores permanecem incluídas; o instalador real com SDK simulado cobre 78 cenários de falha.

A conferência final compara os fontes com os arquivos realmente compilados, valida as duas partições, os 48 projetos de página, o cabeçalho/tamanho do TFT e os hashes do pacote. Relatórios: VALIDACAO_3_1_9.json, testes/RESULTADO_3_1_9.json e testes/AUDITORIA_TELAS_3_1_9.json.

## Validação ainda necessária no aparelho
Não há nova medição física desta versão. Conferir abertura/retorno das telas, toque durante consulta lenta, cancelamento/troca de rede, download no cartão, ciclo completo de instalação e RAM após Bluetooth/REC. A fila principal ocupa cerca de 6 KB fixos adicionais; o valor global do compilador não mede o heap disponível após iniciar os rádios. Repetir a captura de OTA TOQUE, OTA TELA, OTA REDE, OTA HTTP reutilizada e OTA TLS permitirá comparar com o log acima.

Cortes de energia e a estabilidade física do cartão/alimentação continuam sem ensaio nesta revisão. Testes de software não garantem ausência de todas as falhas. Tokens e senhas não devem ser enviados junto dos logs.

## Release
https://github.com/ElidioPeirao/eprojects-drive/releases/tag/v3.1.9
