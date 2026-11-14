# DRIVE 3.1.10 — acesso conservador ao cartão de atualização

Controlador 3.1.10; IHM 3.0.3. Fontes e compilados incluídos. Nenhuma gravação/leitura USB ou controle de janelas foi realizado nesta revisão.

## Resultado da atualização para 3.1.9 observada no log
A instalação terminou. O log enviado pelo usuário confirma download do firmware de 1.446.496 bytes, download do atualizador de 1.239.808 bytes, validação do atualizador novo, fase 4 (concluída) e inicialização normal do DRIVE 3.1.9. Não há panic ou brownout nessa captura. Os resets por software correspondem à troca de aplicações e ao retorno ao painel.

Houve uma falha de escrita real: offset 314.880, pedido 512, gravado 0, posição 0xFFFFFFFF e errno=5 (EIO), durante o download do atualizador a 4 MHz. O cartão tinha espaço disponível. A tentativa limitada desde zero a 1 MHz completou o arquivo, que foi verificado antes da instalação. O mecanismo impediu instalar esse arquivo incompleto.

O status inicial phase=7 SD=0 foi emitido antes da montagem do cartão; depois aparece phase=4 SD=1. Esse status inicial não é uma segunda falha de cartão. A resposta da página concluída de 1.515 ms é uma medida de latência. A linha com caracteres corrompidos não permite identificar sua causa pelo arquivo de texto e não vem acompanhada de panic/reset inesperado.

O usuário confirmou fios de aproximadamente 10 cm, Nextion alimentada pelo 5V/VIN do ESP via USB e SD pelo 3,3V do ESP. O log não comprova se a origem física foi cartão, contato, sinal SPI ou alimentação. Sucesso em uma tentativa a 1 MHz não garante estabilidade em todas as situações.

## Correção desta versão
- Acesso ao cartão começa em 1 MHz, inclusive quando ainda existe uma configuração antiga de 4 MHz ou um valor inválido.
- Uma configuração conservadora já salva de 400 kHz é respeitada. O firmware principal e o atualizador usam a mesma política para download, recuperação e instalação do atualizador.
- Uma falha de armazenamento/integridade ainda admite somente uma repetição do arquivo inteiro, agora a 400 kHz. Se o arquivo completar e for verificado, essa velocidade é salva. Não há repetição infinita, promoção para clock maior nem formatação automática.
- O log informa explicitamente o início e o resultado da montagem para distinguir inicialização de falha.
- O arquivo só assume o nome definitivo após tamanho e SHA-256 corretos. Os componentes são conferidos antes de começar a instalação.

A 3.1.9 já salva 1 MHz depois da tentativa que funcionou. Portanto, o aparelho desse log deve continuar nessa velocidade nas próximas atualizações. A 3.1.10 torna esse comportamento o padrão também para configurações antigas e acrescenta a tentativa inferior.

## Instalação
No DRIVE Studio, carregue Pacote_DRIVE_3_1_10.zip e marque SOMENTE Controlador. A IHM 3.0.3 não mudou; não é necessário reenviá-la. Fontes do ESP e o HMI também estão incluídos.

Depois de receber a release mais recente, o atualizador 3.1.9 pode oferecer a 3.1.10 por Wi-Fi. O plano automático inclui os componentes diferentes e conserva a tela já correspondente. A mudança de clock do próprio atualizador entra em vigor quando a nova aplicação é instalada; o download inicial é feito pelo atualizador atualmente em execução, que neste aparelho já salvou 1 MHz.

Layout: painel 0x150000 e recuperador 0x10000. O Upload padrão do Arduino IDE não equivale à instalação completa por Studio.

## Validação
44 suites de host aprovadas. A política de clock cobre configurações antigas de 4 MHz, inválidas, padrão 1 MHz e 400 kHz salvos. O downloader real com filesystem/HTTP simulados cobre escritas parciais, falha recuperável/persistente, remount a 400 kHz, cancelamento, falta de espaço, interrupção de rede e SHA incorreto. O instalador real com SDK simulado passa por 80 cenários, incluindo clocks migrados e salvos. As regressões de OBD, racing, perfis, diagnósticos, gravações, interface, rede e recuperação permanecem incluídas.

As duas aplicações são compiladas com DIO/40 MHz e os fontes são comparados com os builds finais. HMI/TFT são idênticos aos da 3.1.9; as 48 páginas, 40 fundos e 22 legendas permanecem conferidos.

## Limites e conferência física
Esta versão não foi gravada no aparelho durante a revisão. Ainda é necessário confirmar novas gravações no cartão, instalação completa, alimentação durante Wi-Fi e escrita, e comportamento em quedas reais de energia. Código não impede todas as falhas físicas de I/O. Reduzir clock é uma mitigação; não substitui verificar a alimentação e o cartão se o erro persistir.

Referência técnica: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/peripherals/sdspi_share.html — a Espressif descreve a redução de clock como medida para investigar instabilidade de sinal no barramento SPI. Isso não determina a causa no aparelho do usuário.

## Release
https://github.com/ElidioPeirao/eprojects-drive/releases/tag/v3.1.10
