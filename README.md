# EPROJECTS DRIVE 1.1.0

Nova interface para Nextion NX4832T035_011, 480 x 320. Atualize o controlador E a IHM: esta versão muda os recursos gráficos e seu contrato com o firmware.

## O que mudou

- Interface escura com cartões, ícones e menu principal de oito atalhos.
- Quatro cores de destaque por perfil: laranja, azul, verde e branco. Botões, ícones decorativos e números acompanham a escolha em Ajustes > Aparência. As cores de aviso, conexão e luzes de troca mantêm seu significado.
- Os seis tamanhos de painel continuam disponíveis, com até 12 indicadores em duas páginas. Toque para estatísticas; segure por 2 segundos para substituir o indicador.
- Racing mantém Histórico, Rearmar, Zerar, Monitor e Sair. O cronômetro conserva o zero inicial e a vírgula.
- Preservados: conexão automática, perfis, alertas, viagens, economia, manutenção, diagnóstico, Freeze Frame, consulta de KM, modo teste e atualização por senha.
- As capacidades OBD são as da 1.0.20. A atualização visual não adiciona sensores que o carro não fornece. Pressão de óleo permanece sem implementação real genérica; a demonstração não comprova suporte do veículo.

## Instalação

1. Extraia TODO o ZIP. Não abra o .ino diretamente de dentro do arquivo compactado.
2. Feche Monitor Serial e qualquer Upload aberto. Confira a COM atual.
3. Grave o firmware 1.1.0 com GRAVAR_UNIDADE.cmd (informe a COM) ou pelo Arduino IDE: ESP32 Dev Module clássico, Espressif 3.3.2, Huge APP (3MB No OTA). Mantenha todos os .h e .cpp na pasta NextionBluetooth.
4. Na tela antiga, Ajustes > Atualizar continua acessível. Se a tela não responder, execute LIBERAR_ENVIO.cmd e informe a COM e sua senha. Não foi criado acesso sem senha.
5. Abra ihm/EPROJECTS_DRIVE_1_1_0.HMI no Nextion Editor. Compile e envie pela mesma COM, a 115200, com a ponte autorizada. Feche o Monitor Serial. Mantenha a alimentação durante todo o envio.
6. Ao terminar, confirme a atualização na tela. Confira 1.1.0 na Central do Sistema e teste os quatro temas em Aparência.

Não apague toda a flash: perfis, configurações e históricos usam os formatos anteriores. O pacote não solicita instalação nem apaga dados automaticamente. O utilitário GRAVAR_UNIDADE depende do Arduino CLI já configurado neste computador; em outro computador, use o Arduino IDE configurado.

## Verificação

Firmware compilado: 1.313.259 bytes de programa (41% da partição de 3 MB), 69.448 bytes de variáveis globais (21%). Isso não mede o pico de memória dinâmica durante uso.

20 testes de regressão em C; testes de leitores e telas de DTC, Freeze Frame e KM; troca de cartões/perfis e estatísticas. Quatro temas: 432 quadros de painel, 1.492 regiões numéricas comparadas pixel a pixel e 56 quadros de cronômetro. Contrato de 347 manipuladores de eventos preservado. 341 áreas de toque verificadas sem sobreposição entre botões.

IHM compilada no Nextion Editor: 0 erros e 1 aviso de sobreposição entre o texto Limpar e sua área de toque. A compilação e os hashes dos arquivos estão registrados no MANIFESTO.json. Teste físico desta versão no aparelho e no veículo ainda pendente. Não há garantia de ausência absoluta de bugs.

## Arquivos

- firmware/NextionBluetooth: código-fonte completo.
- instalacao/principal: binários do controlador.
- ihm: projeto da IHM; TFT compilado incluído (15.928.792 bytes; 0 erros no Editor).
- assets/tema0 a tema3: prévias renderizadas do projeto, com valores ilustrativos.
- output/pdf/Guia_DRIVE_1_1_0.pdf: guia visual de instalação e personalização.
- testes e MANIFESTO.json: evidências e integridade da entrega.

O manual funcional 1.0.20 é mantido como referência, com imagens do estilo anterior. Use este guia para as novidades visuais e a instalação 1.1.0.

Correção do liberador: o reconhecimento da mensagem ENVIO AUTORIZADO aceita também a versão 1.1.0. A autorização na tela Atualizar continua necessária; LIBERAR_ENVIO é a alternativa pelo USB com senha.
