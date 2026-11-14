# DRIVE 3.1.7 — reduzir repetições da interface de atualização

Controlador 3.1.7; IHM 3.0.3. O usuário confirmou que a consulta de versões funciona na 3.1.6, mas informou atraso de 2–3 segundos em vários botões, enquanto digitar no teclado continua rápido.

## O que foi encontrado e alterado
A mudança da mensagem de progresso chamava page wifiProgresso outra vez. Isso redesenhava a página e executava sua inicialização mesmo quando somente o texto precisava mudar. A lista de redes e versões também recarregava a página em atualizações de conteúdo. Agora a página só é carregada quando seu nome muda. Textos, imagens e visibilidade iguais não são reenviados. A cache compara valores completos, é limitada a 2.256 bytes de RAM e é invalidada ao trocar de página. Campos excedentes ao limite da cache continuam sendo enviados normalmente.

Nos testes das funções reais da interface, uma troca de mensagem passou de 11 comandos com recarga para 2 comandos de atualização, sem comando page. A redução de comandos não comprova uma redução proporcional do tempo físico: ainda falta medir no aparelho.

A busca também desconectava e iniciava o Wi-Fi antes de cada consulta. A conexão atual agora é reaproveitada se o SSID e a senha configurada coincidem com o pedido. Mudar a rede ou a senha força uma nova associação. São mantidos configuração UTC, sincronização NTP, validação de certificados e o filtro de memória da 3.1.6. Conectar à rede pela primeira vez e consultar o servidor ainda levam o tempo necessário de rede.

## Medição para separar as causas
A medição é passiva, sem esperar confirmação no fluxo dos toques. O comando sendme retorna a página depois dos comandos anteriores. O decodificador distingue essa resposta dos pacotes de toque e de valores numéricos; não registra coordenadas nem caracteres/senhas.

- OTA TOQUE: tela=N nativa=1 processamentoMs=X redeOcupada=0/1 — tempo gasto pelo controlador ao tratar o toque. Não mede o tempo que o dedo ficou pressionado nem o atraso antes de o pacote chegar ao controlador.
- OTA TELA: pagina=N telaMs=Y comandos=Z — intervalo até a resposta da Nextion após os comandos. Inclui transporte serial e a fila da tela, não é uma medição isolada do LCD.
- OTA REDE: reutilizada=1 associacaoMs=X — confirma quando a conexão já existente foi mantida.
- OTA TELA: buffer de comandos cheio — informa uma resposta de overflow da Nextion e invalida a cache de estado.

A primeira amostra pode incluir a inicialização do recuperador; para analisar navegação, use as linhas depois de OTA TOQUE. Ausência de amostra não bloqueia a tela. A medição não atua durante a escrita do TFT/firmware nem durante a digitação no teclado.

Esses dados permitirão confirmar se algum atraso restante está no controlador, na fila/desenho do Nextion ou nas operações de rede. A causa exata dos 2–3 segundos relatados ainda não foi medida no aparelho.

## Instalação
No DRIVE Studio, carregue Pacote_DRIVE_3_1_7.zip nas Versões locais e marque SOMENTE Controlador. Essa seleção instala painel e recuperador. A IHM/TFT 3.0.3 permanece idêntica e não precisa ser recompilada ou reenviada.

Neste layout, não use o Upload padrão do Arduino IDE: o painel deve ficar em 0x150000 e o recuperador em 0x10000. Fontes e dependência ArduinoJson estão incluídos. Nenhuma janela foi controlada e nenhum envio USB foi iniciado nesta revisão. Publicação privada: https://github.com/ElidioPeirao/eprojects-drive/releases/tag/v3.1.7 . Os ZIPs e seus relatórios preservam o estado de validação anterior à publicação.

## Testar no aparelho
Abra a atualização e teste Voltar entre início e lista de redes, navegação da lista e uma nova busca já conectado. Se ainda levar 2–3 segundos, copie as linhas OTA TOQUE, OTA TELA e OTA REDE correspondentes pelo Monitor Serial em 115200, com o Studio desconectado da USB para liberar a porta. Não precisa reenviar firmware para coletar essas linhas após instalar a 3.1.7.

As duas aplicações foram compiladas e conferidas contra os fontes. Testes cobrem cache de páginas, redução de comandos, listas que diminuem, ocultação da mensagem vazia, troca de teclado, pacotes intercalados, fila de medição cheia, rollover do relógio e reutilização/troca de rede e senha, além das regressões anteriores. Testes físicos de latência, Wi-Fi, SD e quedas de energia continuam pendentes.

Referência de sendme/0x66: https://nextion.ca/nis/ .
