# DRIVE 3.1.3 / IHM 3.0.3 — legendas dos botões

Correção do erro mostrado na tela Atualizações: os fundos dos botões eram campos Text vazios sobrepostos às imagens das legendas. A inicialização atribuía novamente texto vazio a esses fundos depois de pintar as imagens, cobrindo os rótulos. Foram removidas 22 atribuições de redesenho nas oito páginas nativas da atualização.

O controlador também passou a exibir fundos antes das legendas e a solicitar redesenho explícito da imagem da legenda ao mostrar um botão. Nas listas de redes/versões, o campo de lista vazia fica oculto enquanto há itens, para não cobri-los.

## Instalar
No Studio 3.0.0, escolha este ZIP e selecione Controlador e IHM. As duas partes contêm correções. A IHM é 3.0.3 e o controlador é 3.1.3. O upload padrão do Arduino IDE não é compatível com os endereços deste layout. Nenhum envio foi iniciado nesta revisão.

## Verificação
O TFT exportado pelo usuário tem 15.429.436 bytes. Os dois aplicativos do controlador foram compilados. Um teste de composição em software reproduziu o apagamento na versão anterior e verificou que as 22 legendas sobrevivem à inicialização na versão corrigida. Os fundos compactados e os controles das outras páginas continuam conferidos. Os testes não substituem o teste de execução no display real; ainda é necessário confirmar o resultado no aparelho.

Preservadas as correções de horário/Wi-Fi, otimização de tamanho e capacidade de autoatualização da manutenção. Não houve publicação automática desta versão no GitHub.

## Publicação 3.1.3
Esta versão inclui o manifesto OTA v2 como asset da release, com firmware, interface e manutenção. A base 3.1.0 ou posterior é necessária para a atualização automática da manutenção. Em versões 3.0.x/anteriores, faça a migração pelo Studio 3.0.0 usando o ZIP completo e selecionando Controlador e IHM. Não use o Upload padrão do Arduino IDE para este layout.

A IHM é destinada à NX4832T035_011 de 480×320; não é um projeto para a NX8048P050-011C. A proposta futura para o display maior não foi implementada.

Compilação e testes locais concluídos; falta confirmar a correção das legendas no display real e realizar ensaios físicos de interrupção de energia. Os metadados dos ZIPs registram o estado no momento da geração, anterior à publicação.
