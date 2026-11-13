# DRIVE — controlador 3.0.2 e IHM 3.0.0

Esta entrega contém a interface de atualização implementada em oito páginas próprias no projeto Nextion: início, redes Wi-Fi, versões, senha, resumo, andamento, erro e conclusão. Os arquivos Arduino/HMI e os binários/TFT estão incluídos.

## Interface
Títulos e botões rasterizados com tipografia Segoe UI, cores preto e laranja e cantos arredondados. Teclado QWERTY com caracteres maiúsculos, minúsculos e símbolos; senha mascarada e mostrar/ocultar. As 40 páginas anteriores são preservadas, exceto pela identificação de versão 3.0.0. Dados variáveis continuam enviados pelo controlador a componentes nativos da IHM.

## Wi-Fi
É possível cancelar uma tentativa e escolher outra rede. As tentativas não se repetem indefinidamente. Após falha, Trocar rede continua disponível quando a instalação ainda não alterou os dispositivos. Durante a escrita dos arquivos de instalação, a mudança de rede não é oferecida.

## Instalar
No DRIVE Studio 3.0.0, selecione este ZIP e os componentes Controlador e IHM/Nextion. A senha de atualização permanece a configurada. Esta revisão muda o aplicativo de manutenção: a instalação inicial precisa incluir o controlador completo, e somente baixar firmware.bin pelo Wi-Fi não atualiza esse aplicativo. Não foi iniciada nenhuma gravação USB nesta revisão.

O controlador aceita temporariamente a IHM 2.1.0, usando a interface antiga de manutenção até o envio da IHM 3.0.0. A interface nova depende dos dois componentes correspondentes deste pacote.

## Validação e limites
Os dois aplicativos do controlador foram compilados e comparados aos fontes. A IHM foi compilada e exportada pelo usuário no Nextion Editor, com 0 erros e 1 aviso. Os testes de preservação de páginas, coordenadas, teclado, política de instalação e estimativa passaram. Ainda não foi testado no equipamento; isso não garante ausência de falhas físicas. A causa dos travamentos anteriores do computador não está confirmada.

O TFT ocupa 16.722.532 dos 16.777.216 bytes disponíveis, restando 54.684 bytes. Novas imagens exigirão otimização dos recursos existentes.
