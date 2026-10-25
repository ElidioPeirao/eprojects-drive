# EPROJECTS DRIVE

Painel automotivo com ESP32, Nextion e leitura OBD2 via adaptador Bluetooth.

**Versao do firmware: 1.0.17. Interface compativel: IHM 1.0.14.**

## Download e instalacao

O pacote pronto para extrair esta na release **v1.0.17** deste repositorio. Os binarios tambem estao em `instalacao/principal/`.

1. Extraia o pacote completo.
2. Para atualizar uma unidade ja com a IHM 1.0.14, grave somente o firmware do ESP32.
3. Para uma unidade nova, grave o firmware e instale `ihm/EPROJECTS_DRIVE_1_0_14.tft` no Nextion.
4. No Arduino IDE: **ESP32 Dev Module**, core Espressif **3.3.2**, **Huge APP (3MB No OTA)**, porta USB correspondente ao aparelho.

`GRAVAR_UNIDADE.cmd` usa COM6 por padrao e aceita outra porta como argumento: `GRAVAR_UNIDADE.cmd COM7`. Depende do Arduino CLI configurado em `ferramentas/arduino-cli.yaml`; ajuste os caminhos locais ao usar outro computador. Pelo Arduino IDE, abra o `.ino` mantendo todos os `.h` e `.cpp` na mesma pasta.

### Envio da IHM por outro numero de COM

O firmware DRIVE precisa estar instalado no novo ESP32 antes da liberacao. Feche Monitor Serial, Plotter e janelas de Upload.

`LIBERAR_ENVIO.cmd` lista as portas e pergunta qual usar. Tambem aceita `LIBERAR_ENVIO.cmd -Porta COM7`. Selecione a mesma porta no Nextion Editor e velocidade **115200**.

Nao use erase flash nem merged.bin para atualizar unidades existentes: perfis e historicos sao persistidos na flash.

## Funcionalidades da 1.0.17

- Segurar um cartao por **2 segundos** abre a substituicao daquele indicador; escolher e tocar **Aplicar** salva no perfil e mantem a posicao.
- Toque curto abre **Atual / Maximo / Minimo / Media**, com reset individual confirmado.
- Arrastar alterna as paginas do painel, com ate 12 indicadores por perfil.
- Sensores sem suporte confirmado ficam apagados e bloqueados para novas escolhas; a substituicao tambem impede duplicatas.
- Mantidas as correcoes de digitos e decimais, repintura de valores constantes e navegacao/reconexao da 1.0.15.
- Racing, shift lights, leitura de falhas, alertas, perfis, viagens, economia, manutencao, monitor e simulacao de teste.
- Bancos de estatisticas reais e simuladas separados. A janela de estatisticas usa os recursos existentes da IHM; a versao da interface permanece 1.0.14.

O suporte de cada sensor depende da ECU. As leituras e as medicoes estimadas por OBD ficam limitadas pela taxa de resposta do adaptador/veiculo. As estatisticas dos indicadores sao da conexao atual e usam apenas amostras validas.

## Hardware do projeto

- ESP32 classico, com Bluetooth classico e BLE; o firmware nao e destinado a ESP32-S2/S3/C3.
- Nextion NX4832T035_011R, 480 x 320, 16 MB.
- UART do display: TX do Nextion -> GPIO16; RX do Nextion <- GPIO17; GND comum. Respeite os niveis eletricos descritos em `Config.h`.
- Adaptador em uso no projeto: USCAN PRO.

## Estrutura

| Pasta | Conteudo |
|---|---|
| `firmware/NextionBluetooth/` | Firmware Arduino completo |
| `ihm/` | Fonte HMI, TFT compativel e projeto gerador |
| `instalacao/principal/` | Firmware, bootloader e tabela de particoes compilados |
| `ferramentas/` | Configuracao local e liberacao de envio |
| `testes/` | Testes, harnesses e evidencias |
| `assets/` | Recursos e previas de verificacao |

## Validacao desta entrega

- Compilacao Arduino CLI/core 3.3.2: **1.283.891 bytes de sketch**, **62.824 bytes globais**.
- **17 programas de regressao aprovados**.
- **70.200 substituicoes** verificadas, preservando ordem, perfil e capacidade.
- Seletor/aplicacao reais em C++: **384 linhas** e casos de Aplicar/Voltar, pagina 2, suporte e persistencia.
- Painel: **108 quadros / 373 regioes numericas** comparadas pixel a pixel.
- Popup: **155 quadros / 620 regioes numericas** para os 30 indicadores.
- Fontes compiladas, HMI/TFT e binarios conferidos; hashes em `MANIFESTO.json`.

Os testes em software nao equivalem a validacao fisica no Nextion/veiculo. A validacao fisica completa desta revisao permanece pendente. Consulte `LEIA-ME_1_0_17.md` e `RELATORIO_1_0_17.md`.

## Senha da unidade

O firmware mantem a configuracao de acesso a atualizacao existente em `UpdateAccess.h`. Este repositorio contem a configuracao completa do projeto.
