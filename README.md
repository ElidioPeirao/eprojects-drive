# DRIVE 3.1.8 — versão mais recente e gravação da atualização

Controlador 3.1.8; IHM 3.0.3. Fontes e compilados incluídos. Nenhum envio ao aparelho foi iniciado nesta revisão.

## Busca de atualizações
A consulta passa a usar /releases/latest, a release estável marcada como mais recente no GitHub. O usuário não vê mais versões antigas. A resposta é filtrada durante a leitura, mantendo a correção de memória e a interface independente da rede.

Uma versão mais recente leva diretamente à comparação dos componentes e ao resumo de instalação, com a versão e o tempo estimado. Se firmware, tela e atualizador já corresponderem ao pacote, aparece “Nenhuma atualizacao disponivel. Seu DRIVE esta atualizado.” A igualdade do número do firmware não oculta uma tela/atualizador ainda pendente; nesse caso, a proposta inclui apenas os componentes diferentes.

Uma release anterior à versão já instalada não é oferecida como downgrade. A comparação considera o número do painel registrado e a versão do atualizador em execução; isso cobre a primeira inicialização depois de uma instalação USB, quando o painel novo ainda não atualizou seu registro. Um download antigo em fase de recebimento é descartado se tentaria voltar uma dessas versões. Etapas que já começaram a gravar a tela/firmware continuam seguindo a recuperação da transação; não são abandonadas por essa regra.

Falha de rede, credencial, resposta ou incompatibilidade não é apresentada como “sem atualização”. O usuário precisa repetir a consulta ou corrigir a condição informada.

## Falha no cartão observada pelo usuário
O log da tentativa anterior confirmou HTTP 200 para um arquivo de 1.444.848 bytes, seguido de “Falha ao gravar no cartao”. Isso localiza a falha na gravação; não comprova se a origem física é cartão, alimentação, contato ou sinal SPI.

A gravação agora usa blocos de até 512 bytes, aceita gravações parciais e verifica o avanço da posição do arquivo. O log registra posição, quantidade pedida/gravada e errno se falhar. Os recursos HTTP e de arquivo são fechados antes de reinicializar o acesso ao cartão.

Após uma falha de gravação, tamanho armazenado ou integridade, há uma única repetição do arquivo desde o byte zero com SPI a 1 MHz. Se funcionar, essa velocidade é salva e usada nas próximas atualizações e na finalização pelo firmware. Não há repetição ilimitada e nenhuma formatação é executada. Erros de rede e falta de espaço mantêm diagnóstico próprio. Arquivos .part antigos são removidos antes de calcular o espaço necessário.

O arquivo só passa ao nome definitivo depois de tamanho e SHA-256 corretos; só após conferir todos os arquivos pode começar a instalação. Leituras reais no cartão, Wi-Fi e alimentação ainda precisam ser testadas no aparelho. Uma falha física persistente não é resolvida por software.

## Instalar esta correção
Carregue Pacote_DRIVE_3_1_8.zip no DRIVE Studio e marque SOMENTE Controlador. Essa seleção grava painel e recuperador; a IHM 3.0.3 permanece byte a byte igual. Como a tentativa no aparelho falhou antes de gravar os arquivos no cartão, o caminho recomendado para receber a correção inicialmente é o Studio via USB.

Não use Upload padrão do Arduino IDE neste layout: painel em 0x150000 e recuperador em 0x10000. A dependência ArduinoJson e sua licença estão incluídas; não é necessário instalar uma biblioteca separada.

## Conferência no aparelho
1. Abra a busca. Deve aparecer apenas a proposta da release mais recente; se todos os componentes já estiverem nela, deve aparecer a mensagem de nenhuma atualização.
2. Faça o download quando houver versão mais recente. Observe OTA SD no Monitor em 115200. Uma repetição controlada informa “repetindo arquivo desde zero com SPI a 1 MHz”.
3. Se persistir, copie “OTA SD: escrita falhou ... errno=...” e OTA ERRO. Essas informações ainda são necessárias para diagnosticar a causa física. Não envie token ou senha.

## Validação
39 suites de host aprovadas, incluindo comparação numérica de versões, bloqueio de downgrade, firmware igual com componentes pendentes, resposta /latest como objeto, parser com memória limitada, gravações parciais, falha persistente, remount, interrupção de rede, cancelamento, espaço insuficiente e remoção de .part antigo. O código real do download é executado com filesystem e rede simulados. O driver de finalização foi exercitado em 78 cenários simulados, incluindo velocidade salva e configuração inválida.

As duas aplicações foram compiladas e conferidas contra os fontes, com limites reais de partição. Falta validar a gravação no cartão do usuário, o ciclo completo de instalação Wi-Fi e o resultado visual no aparelho. Os testes não garantem ausência de falhas.

Release privada: https://github.com/ElidioPeirao/eprojects-drive/releases/tag/v3.1.8 . Os metadados dos ZIPs preservam o estado anterior à publicação.
