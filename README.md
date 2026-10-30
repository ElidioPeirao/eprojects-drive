# EPROJECTS DRIVE 1.2.2 / Studio 1.1.0

Firmware e IHM compilados em instalacao/principal e ihm. O pacote pronto para o atualizador esta em Pacotes e nas Releases.

- Controlador 1.2.2; IHM 1.1.3; ESP32 original, flash 4 MB e Huge APP 3 MB.
- Studio: painel, graficos, sessoes, logs, diagnostico pelo PC e Central de Atualizacoes (ZIP/GitHub, retorno e recuperacao).
- Fontes desktop em desktop; build com .NET SDK 10: dotnet publish desktop/DriveStudio.csproj -c Release -r win-x64 --self-contained true.
- Firmware completo em firmware/NextionBluetooth; Arduino-ESP32 3.3.2, Huge APP.
- Projeto HMI autocontido; TFT ja compilado. Nao precisa reenviar se a IHM 1.1.3 ja esta instalada.
- Use pacote Windows completo do Studio 1.1.0 (inclui gravador e firmware auxiliar) para instalar direto pelo aplicativo.
- Leituras, gravacao e conexao Bluetooth sao interrompidas durante a instalacao; o controlador reinicia e tenta reconectar.
- Testes automatizados passaram. Envio/retorno/recuperacao fisicos ainda precisam de validacao no aparelho.

As versoes historicas mantem seus binarios originais. As Releases incluem ZIP com manifesto/checksums para o Studio.
