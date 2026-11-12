# DRIVE 3.0.0 — Wi-Fi e microSD (candidato de teste)

O DRIVE Studio nao foi modificado. Esta entrega altera o controlador e acrescenta
um botao na tela Atualizacoes da IHM. As telas Wi-Fi e instalacao sao desenhadas
pelo atualizador de recuperacao no proprio Nextion.

## Estado da entrega

Compilacao do painel e recuperador, verificacao de tamanho/particoes e testes de
validacao estao incluidos. A IHM foi compilada manualmente pelo proprietario.
Ainda sao necessarios testes fisicos de Wi-Fi, SD, transferencia Nextion e cortes
de energia. Compilacao bem-sucedida nao equivale a esses testes de bancada.

## Primeira instalacao

Esta versao usa DUAS aplicacoes: recuperador em 0x10000 e painel em 0x150000.
Ela NAO e um ZIP de atualizacao do Studio atual e NAO deve ser enviada pelo botao
Enviar padrao do Arduino IDE. Esse botao usa 0x10000 e substituiria o recuperador.
As fontes podem ser abertas e compiladas normalmente; a instalacao deve respeitar
os enderecos do pacote.

1. Preserve uma copia dos logs importantes antes de qualquer migracao.
2. Instale a IHM EPROJECTS_DRIVE_2_1_0.tft pelo procedimento Nextion ja utilizado.
3. Feche Studio, Monitor Serial e janelas de envio.
4. Execute no PowerShell: `& .\ferramentas\INSTALAR_INICIAL_USB.ps1 -Port COM5`.
   Ajuste a porta se necessario. A alimentacao deve permanecer estavel durante
   esta PRIMEIRA instalacao USB; a recuperacao SD protege as instalacoes futuras.
5. Com a tela do recuperador aberta, execute
   `& .\ferramentas\CADASTRAR_TOKEN.ps1 -Port COM5` e cole o token quando solicitado.
   A entrada fica oculta. Use token GitHub fine-grained com Contents: Read-only
   somente para ElidioPeirao/eprojects-drive. Nao envie o token pelo chat.
6. Coloque um microSD FAT32 no modulo, selecione o Wi-Fi 2,4 GHz, informe a senha
   pelo teclado da tela e procure versoes compativeis publicadas no GitHub.

Alternativa se ainda nao houver uma IHM funcional: primeiro instale o controlador
pelo USB, cadastre o token pelo USB e use o recuperador para baixar uma release
compativel que contenha a IHM. O recuperador usa fontes ja existentes na IHM
atual; se ela estiver completamente corrompida, recupere inicialmente o TFT pelo
metodo serial/cartao do fabricante. Esta primeira recuperacao nao e prometida sem
uma fonte de texto valida no display.

## Uso normal

Ajustes -> Atualizacao -> senha -> Buscar Wi-Fi. O painel para durante a
manutencao; Bluetooth nao e mantido conectado enquanto Wi-Fi/instalacao rodam.
Ao confirmar o fim, o sistema reinicia e tenta reconectar ao adaptador salvo.
Token e Wi-Fi ficam na NVS, nao nas fontes, logs ou arquivos do cartao. NVS nao
esta criptografada nesta entrega; acesso fisico especializado pode recuperar
segredos. Nao sao ativados eFuses nem bloqueios irreversiveis.

## Queda de energia e erros

- Download interrompido: arquivo .part nunca e instalado; na proxima ligacao o
  download e refeito, aproveitando arquivos completos cujo SHA-256 confere.
- Todos os arquivos sao baixados e verificados antes de alterar qualquer tela.
- A selecao de boot permanece no recuperador enquanto a instalacao esta pendente.
- TFT interrompido: tentativa de reenvio completo desde o inicio, sem depender do
  menu ou senha da IHM. Ligue ESP e Nextion juntos apos uma queda; a confirmacao
  dos blocos tem timeout. Nem todo estado de falha do Nextion foi testado ainda.
- Firmware interrompido: o recuperador nao e sobrescrito; a proxima inicializacao
  regrava o painel a partir do arquivo completo do cartao.
- Falha persistente: uma tentativa por inicializacao, seguida de erro/repeticao
  manual; nao ha reinicio infinito automatico. O erro tambem aparece no USB.
- Cartao retirado/corrompido: nao ha promessa de recuperar arquivos que deixaram
  de existir. Recoloque o cartao correto ou use a recuperacao USB.
- Nao e permitido abrir um painel antigo depois de comecar a modificar a IHM.
- A chave pode expirar/revogar; recadastre pelo mesmo script USB.

## Publicacao de versoes no GitHub

Somente releases compativeis com o layout `esp32-classic-recovery-v1` devem ser
oferecidas. ZIPs antigos Huge APP nao sao instalaveis por este fluxo.
Cada release precisa de tres assets: firmware.bin, EPROJECTS_DRIVE_2_1_0.tft
(ou nome correspondente) e drive-ota.json. O manifesto contem URLs de assets API,
tamanho e SHA-256. O arquivo ferramentas/criar_manifesto_ota.py gera o manifesto
a partir do JSON da release depois de enviar os dois binarios. Nao coloque o
token dentro do manifesto. Enquanto uma release compativel nao for publicada,
a tela exibira que nao ha versoes disponiveis; as releases antigas nao bastam.
O recuperador lista ate dez releases compativeis nas quinze releases mais recentes.

## Hardware e layout

microSD: GND->GND; MISO->19; CLK->18; MOSI->23; CS->27; 3.3V->3V3.
Nextion: RX do ESP16, TX do ESP17, UART115200. Modelo NX4832T035_011.
NVS mantida em 0x9000/0x5000, SPIFFS mantido em 0x310000/0xe0000 e
coredump em 0x3f0000/0x10000. Nunca use erase-flash para atualizacao normal.
Nao envie bootloader, tabela ou recuperador pela Internet: a atualizacao remota
altera somente o painel e a IHM. Alteracoes futuras do recuperador exigem USB.

## Selecao automatica dos componentes

Nao existe escolha manual de firmware/IHM. O pacote declara uiVersion e
uiSignature; o recuperador consulta ui e uisig no Nextion, e compara SHA-256
do firmware com a particao do painel. Baixa e instala somente componentes
diferentes. Se tudo corresponde, informa Sistema atualizado sem downloads.
Uma IHM que nao responde sua identidade nao e presumida igual: sera reinstalada.
A assinatura da interface deve mudar quando a interface publicada mudar.
A assinatura e uma identidade de build, nao uma leitura integral da flash
do Nextion. O SHA do ultimo TFT instalado por este recuperador tambem e salvo.

O plano automatico fica persistido antes da instalacao. A retomada apos queda
de energia conserva esse plano e nao recalcula os componentes parcialmente
gravados como se fossem uma instalacao normal.

PUBLICAR_OTA.py prepara os assets e manifesto como rascunho usando um token
de Contents WRITE informado com entrada oculta. O token de publicacao nao
e salvo e deve ser diferente do token somente-leitura cadastrado no aparelho.
A opcao explicita --publish publica a release; sem ela o aparelho nao a lista.
Esse utilitario nao foi executado contra o GitHub nesta entrega.

Manutencao SD pelo USB do recuperador: OTA:FORMAT. Somente com fase ociosa; tenta montar em 400 kHz e permite criar filesystem se estiver ausente/incompativel. Nao formata automaticamente no boot. Um cartao que ja monta nao e apagado por esse comando. Se a comunicacao eletrica falhar, nao e possivel formatar. Depois realiza teste de gravacao/leitura e remove apenas o arquivo de teste.

## Alteracoes da versao 3.0.0

Somente tags estaveis v3.0.0/3.0.0 em diante sao listadas. O manifesto tambem
precisa declarar uma versao >=3.0.0, igual a tag escolhida; nomes como latest,
versoes incompletas, prereleases, metadados e zeros a esquerda sao recusados.
O filtro de versao nao substitui a verificacao de modelo, layout e identidade
de interface do pacote. Continuam obrigatorios todos esses controles.

O usuario escolhe a versao, ve os componentes decididos automaticamente e o
tempo estimado total, e confirma Atualizar agora. Nao ha selecao manual de
Sistema/Tela. A estimativa considera somente os componentes alterados,
arquivos completos ja presentes, download, verificacao e instalacao. Usa a
velocidade de download medida anteriormente quando disponivel; na primeira
atualizacao usa um valor inicial. E uma estimativa, nao um prazo garantido.

A tela nao mostra SD, GitHub nem token. Informacoes tecnicas ficam no USB
e na documentacao de manutencao. Ao abrir, o aparelho usa o Wi-Fi salvo e
consulta as versoes; pede a rede/senha se ainda nao houver uma rede salva.
Erros de autenticacao mostram indisponibilidade do servico ao usuario.
A senha de acesso a manutencao permanece 1812.

A IHM em flash permanece versao 2.1.0, compativel com o painel 3.0.0. Seu TFT
e o mesmo que ja esta sendo enviado nesta sessao. Os novos menus de
atualizacao sao desenhados pelo recuperador 3.0.0; nao exigem outro TFT.
O pacote inicial deve instalar tambem o recuperador 3.0.0 por USB para ativar
esses menus, filtro e resumo. Atualizar apenas o painel pela recuperacao
2.1.0 nao altera o codigo do recuperador antigo.

NAO instale este pacote enquanto o envio da IHM estiver em andamento.
Nenhum envio 3.0.0 foi executado automaticamente. O Studio permanece intacto.

Migracao do aparelho desta sessao: a chave ja foi cadastrada na 2.1.0. O instalador 3.0.0 preserva sua area NVS e nao exige cadastrar novamente. Aguarde a transferencia da IHM terminar antes de executar o instalador USB. Nao e necessario enviar outro TFT: a interface em flash permanece 2.1.0, e o painel e recuperador passam para 3.0.0.
