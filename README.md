# DRIVE 3.1.11 — nomes dos cartões e transição da atualização

Controlador 3.1.11; IHM 3.0.3. Fontes e compilados incluídos. Não houve acesso à USB do aparelho, gravação ou controle de janelas nesta revisão.

## Nomes e unidades dos indicadores
O firmware anterior ocultava tLabel/tUnit e desenhava seus textos separadamente. Uma repintura de componentes podia apagar esse desenho sem invalidar o cache dos nomes. Os valores continuavam sendo desenhados, deixando cartões sem identificação, como na foto com seis itens.

Os nomes e unidades passam a usar os campos nativos já existentes na IHM. A atualização dos campos/visibilidades de todos os cartões termina antes de começar o desenho dos números. Se um campo nativo muda, todos os valores numéricos visíveis são redesenhados; nomes e unidades também participam da reparação periódica, mesmo sem nova amostra OBD.

Foram preservados valores com zero inicial, decimais, unidades, estados SEM PID/SEM INFO/sem amostra, seleção, troca por toque longo, perfis, estatísticas e estilos. Valores longos que não cabem nos sprites usam o campo de texto nativo antes da pintura dos demais cartões.

## Cabeçalho e controles
A posição antiga de REC sobrepunha o paginador e seu botão Próximo. No painel, paginação e REC agora são desenhados numa faixa compacta entre o título e o ícone de conexão. Os botões de paginação continuam disponíveis e o REC mantém o tempo decorrido em uma segunda linha enquanto grava. As áreas de toque usam as mesmas coordenadas do desenho; os hotspots originais sobrepostos são desativados.

Não há tentativa de alterar x/y/w/h de componentes no Nextion Basic em execução. O paginador nativo é ocultado e seu desenho/toque é tratado pelo firmware. O título do perfil, o ícone e o texto da conexão mantêm suas áreas. Nas outras páginas, REC conserva a posição anterior. O leitor de gestos aceita o toque no cabeçalho também quando o Basic informa 0,0 na soltura.

## Pausa ao abrir a atualização e voltar
O usuário confirmou que a tela retomava depois de alguns segundos. Essa troca executa um reinício intencional do ESP entre painel e atualizador. O painel voltava a esperar 900 ms e procurar a velocidade serial começando em 9600, embora a tela já estivesse ligada em 115200; depois esperava mais 600 ms.

O retorno confirmado por marcador de uso único e reset por software usa a velocidade conhecida, dispensando essa procura e a espera de 600 ms. A entrada confirmada no atualizador dispensa a espera fixa de 1.200 ms destinada à partida da tela. Na partida normal e nos caminhos de manutenção USB, a detecção continua disponível. Os marcadores são consumidos e não permitem acelerar uma partida após queda de energia apenas por existir um registro antigo.

O botão mostra Preparando atualização imediatamente, antes das gravações de estado. Antes de reiniciar, aparece Abrindo atualizações ou Voltando ao painel. A UART é drenada para a mensagem chegar à tela. O reinício e a inicialização do rádio continuam existindo; esta revisão não promete transição instantânea ou latência física ainda não medida.

## Instalação
No DRIVE Studio, carregue Pacote_DRIVE_3_1_11.zip e marque SOMENTE Controlador. Essa seleção instala painel e atualizador, ambos revisados. A IHM 3.0.3 já contém os campos necessários e não mudou: não precisa recompilar nem reenviar o TFT.

Pelo Wi-Fi, o plano automático compara os componentes; deve preservar a tela 3.0.3 já correspondente. O primeiro download e a transição até a nova aplicação ainda usam o atualizador atualmente instalado.

Layout mantido: painel em 0x150000, recuperador em 0x10000. Upload padrão do Arduino IDE não equivale à instalação completa pelo Studio. A política conservadora do SD da 3.1.10 continua ativa: 1 MHz por padrão e uma tentativa limitada a 400 kHz em falha de armazenamento.

## Validação
47 suites de host aprovadas, incluindo:
- renderizador real em 186 combinações de quantidade (1 a 6) e indicador, com perda de amostra/retorno, leitura constante, reparação periódica, zero/decimal e SEM PID;
- cabeçalho real em 36 combinações de layout/paginação/REC, conferindo texto, tempo, cache, geometria, ausência de sobreposição e pacotes de toque normais/soltura em 0,0;
- troca real de aplicação com falha de partição/NVS/seleção de boot, mensagem antes do reset, bloqueio de saída nas fases críticas e caminhos de retorno normal/rápido;
- inicialização do atualizador com marcador, reset por software ou partida fria, mantendo recuperação pendente;
- regressões de OBD, racing, perfis, diagnósticos, gravações, rede, SD e atualização, incluindo 80 cenários do instalador com SDK simulado.

O modelo de repintura do teste é conservador; não constitui uma emulação completa do Nextion. As duas aplicações ESP32 são compiladas, os fontes comparados com o build final, e os limites de partição/TFT e as 48 páginas da IHM são conferidos. HMI e TFT são byte a byte iguais aos da 3.1.10.

## Ainda depende do aparelho
Confirmar nomes/unidades nos layouts de 1 a 6 cartões, troca de perfis, estado SEM PID e retorno ao painel com valores estáveis. Medir novamente a transição para confirmar a redução de espera. Conferir paginação, REC e seu tempo na tela física. Verificações de alimentação, gravação no SD e cortes reais de energia continuam pendentes. Testes de software não garantem ausência de todas as falhas.

## Release
https://github.com/ElidioPeirao/eprojects-drive/releases/tag/v3.1.11
