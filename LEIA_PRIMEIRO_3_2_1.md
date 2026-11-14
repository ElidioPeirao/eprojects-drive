# DRIVE 3.2.1 — biblioteca de diagnóstico no cartão

Controlador e atualizador **3.2.1**, IHM **3.0.3**, ESP32 clássico e Nextion **NX4832T035_011**. Fontes e arquivos compilados incluídos. Não é uma adaptação para o futuro display de 5 polegadas.

## Correção 3.2.1 — cartão indisponível ao consultar

A mensagem de montagem após um download Wi-Fi foi relatada com o módulo e cartão conectados. A causa física específica ainda não foi confirmada por logs. A revisão faz no máximo duas tentativas pelo worker: usa a velocidade salva, reinicia SPI/SD e repete a 400 kHz se necessário. Não formata o cartão. Uma velocidade menor que funcionou fica salva.

A consulta do painel reserva apenas um arquivo FAT aberto, suficiente para a biblioteca, reduzindo a reserva de heap enquanto o Bluetooth e o gravador estão ativos. Quando a biblioteca não pode ser lida, os códigos genéricos já conhecidos no firmware continuam acessíveis na tela de detalhes, tanto em teste quanto com veículo real, identificados como Base interna / PT. Isso não simula o sucesso do cartão nem substitui as 30.918 definições externas. Códigos desconhecidos não recebem descrições inventadas.

Na tela de detalhes, Reler permite tentar o cartão novamente após uma falha. A serial registra `DTC SD:` com tentativa, SPI, resultado, heap e maior bloco, e distingue montagem, arquivo ausente e catálogo inválido. Se continuar falhando, essas linhas são necessárias para distinguir problema de memória, comunicação, alimentação e conteúdo. Nenhum token ou senha é registrado.

O arquivo de biblioteca é idêntico ao da 3.2.0. Não precisa copiá-lo novamente quando ele já foi baixado e conferido. IHM/TFT continuam iguais. No Studio, basta o componente Controlador; pelo Wi-Fi, o plano seleciona os componentes automaticamente.

## O que foi acrescentado

- **30.918 definições**, correspondentes a **15.202 códigos distintos**, em **51 contextos**: padrão genérico, marcas e ECUs. Um mesmo código de fabricante pode ter significados diferentes entre marcas.
- 9.574 definições genéricas e 21.344 de fabricante/ECU. **211 títulos em português revisados**; os demais preservam o inglês original e são identificados como “Original EN”. Nenhuma tradução automática foi inventada para completar a base.
- Consulta das falhas lidas pelo veículo e consulta manual offline, mesmo sem conectar ao OBD.
- Seleção persistente de marca/ECU; definições padronizadas têm prioridade. Nunca utiliza a descrição de outra marca como substituta.
- Tela de leitura completa, com paginação, alternância PT/EN e identificação da fonte.
- Consulta assíncrona: a IHM apenas agenda pedidos. O serviço de armazenamento existente lê o cartão, com cache limitado; a base inteira não ocupa a RAM nem a flash do ESP.
- Download automático da biblioteca pelo atualizador Wi-Fi. Ela só se torna ativa depois da conferência SHA-256 e do formato. A versão anterior não é sobrescrita durante a transferência.

## Como instalar

**Pelo Wi-Fi:** procure atualizações e instale a versão 3.2.1. O sistema compara automaticamente os componentes. Após concluir o controlador e o atualizador, baixa e confere a biblioteca. A IHM 3.0.3 é a mesma da versão anterior e não precisa ser reenviada se já estiver instalada corretamente.

**Pelo DRIVE Studio:** carregue `Pacote_DRIVE_3_2_1.zip` da Biblioteca local e selecione **somente Controlador**. Esse componente do pacote instala painel e atualizador; ambos são necessários. Depois, no aparelho, use Buscar atualizações uma vez: se os executáveis já estiverem corretos, será oferecida apenas a biblioteca. O Studio não copia arquivos para o cartão nessa etapa.

**Alternativa manual:** desligue o aparelho, coloque o cartão no leitor do computador e copie o conteúdo de `cartao` para a raiz do cartão. O resultado inicial deve ser `/drive-dtc/library.bin`. Não formate o cartão e não remova os arquivos existentes. Na primeira instalação, sem uma biblioteca ativa anterior, esse é o caminho padrão. Se já houver uma biblioteca gerenciada por Wi-Fi, prefira a atualização Wi-Fi: ela administra a referência persistente do arquivo ativo.

O projeto Arduino está em `firmware/NextionBluetooth/NextionBluetooth.ino`. Enviar apenas esse sketch pelo Arduino **não atualiza o aplicativo de manutenção**; para obter a instalação automática da biblioteca, instale também o atualizador pelo pacote do Studio. Os projetos HMI/TFT originais continuam em `ihm`.

## Como usar

1. Abra **Ajustes → Sistema → Base DTC**, sem necessidade de conectar ao veículo. O atalho Monitor continua disponível ao lado.
2. Escolha **Marca / ECU** se quiser consultar códigos específicos. A seleção só fornece contexto para a descrição; não altera a comunicação ou o protocolo OBD do carro.
3. Em **Consultar código**, escolha P, C, B ou U e digite os quatro caracteres. O primeiro dígito só admite 0 a 3.
4. Na lista de falhas do veículo, abra o detalhe e toque em **Ver na biblioteca** para consultar o mesmo código.
5. Use PT/EN para o título revisado, quando existente, ou o original. O botão de página permite ler textos longos.

Se o cartão não responder ou a biblioteca não estiver instalada, os códigos continuam visíveis e o pequeno conjunto de descrições internas permanece disponível. Use Reler cartão para tentar novamente após corrigir a instalação. Uma ausência não causa tentativas de montagem contínuas.

## Download interrompido e recuperação

A biblioteca nova usa um nome derivado de seu SHA-256. A referência persistente só muda após a conferência. Se faltar energia durante o download, a anterior permanece ativa; a operação pode ser retomada pelo atualizador, reenviando o arquivo completo, sem retomada de bytes. O estágio persistente da biblioteca não chama a gravação de firmware.

Falha ao baixar a biblioteca é indicada como **Biblioteca pendente**: o sistema já instalado continua acessível pelo botão Voltar ao painel. Não é necessário reinstalar firmware por causa de uma biblioteca pendente. A estabilidade elétrica do conjunto continua dependendo da alimentação e das conexões físicas.

## Conteúdo e limites

Dados comunitários de OBDex, AutoDiag2 e Wal33D, com commits, conflitos, atribuições e licenças preservados em `biblioteca`. A base derivada está sob ODbL-1.0/DbCL-1.0, com os avisos das fontes CC0/MIT incluídos. O binário de uso também contém os créditos e textos das licenças. `biblioteca/definicoes.csv`, `fontes_normalizadas.json.gz` e `ferramentas/construir_biblioteca_dtc.py` permitem inspecionar e reconstruir a base sem dependências adicionais do Python.

Foram removidos registros vazios, reservados, placeholders, códigos específicos sem fabricante e conjuntos com problemas identificados. As fontes divergem em algumas descrições; a prioridade aplicada e as alternativas ficam documentadas em `CONFLITOS.json`. São referências, não documentação oficial de todas as montadoras: confirme ano, motor e módulo antes de interpretar um código específico.

Ter uma descrição na biblioteca **não significa que o DRIVE passou a consultar ABS, airbag ou todos os módulos**. A abrangência de leitura depende dos protocolos e serviços efetivamente suportados pelo veículo e pelo adaptador.

## Validação

52 suítes de testes de software, duas compilações ESP32 e validação do pacote pelo leitor do Studio. O leitor real percorre todas as 30.918 definições em PT/EN; valida isolamento por contexto, prioridade genérica, limites de memória, dados corrompidos e falhas de leitura. O serviço assíncrono e a tela são exercitados com o código de produção. Testes existentes de OBD, indicadores, perfis, Racing, REC e atualizações foram mantidos.

HMI/TFT 3.0.3 permanecem idênticos. Nenhuma janela foi controlada nem firmware enviado ao aparelho nesta revisão. **Validação física pendente:** leitura com o cartão real, aparência e toque, atualização Wi-Fi completa, interrupção real de energia e comportamento no veículo.
