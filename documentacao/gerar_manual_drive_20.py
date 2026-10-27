from pathlib import Path
from xml.sax.saxutils import escape
import json, re
from PIL import Image as PILImage
from reportlab.pdfgen import canvas
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Paragraph, Spacer, Table, TableStyle, Image

ROOT=Path(__file__).resolve().parent.parent
OUT=ROOT/'output/pdf';OUT.mkdir(parents=True,exist_ok=True)
DEST=OUT/'Manual_EPROJECTS_DRIVE_1_0_20.pdf'
A=ROOT/'assets';TMP=ROOT/'tmp/pdfs';TMP.mkdir(parents=True,exist_ok=True)
for name,path in [('Drive','C:/Windows/Fonts/arial.ttf'),('DriveBold','C:/Windows/Fonts/arialbd.ttf'),('DriveMono','C:/Windows/Fonts/consola.ttf')]:pdfmetrics.registerFont(TTFont(name,path))
pdfmetrics.registerFontFamily('Drive',normal='Drive',bold='DriveBold',italic='Drive',boldItalic='DriveBold')
BLACK=colors.HexColor('#101419');INK=colors.HexColor('#202833');MUTED=colors.HexColor('#626D78');ORANGE=colors.HexColor('#F57819');LIGHT=colors.HexColor('#F2F4F6');LINE=colors.HexColor('#DDE2E6');PALE=colors.HexColor('#FFF2E6')
PW,PH=A4;M=44;W=PW-M*2
S={
 'body':ParagraphStyle('body',fontName='Drive',fontSize=9.5,leading=14,textColor=INK,spaceAfter=8),
 'small':ParagraphStyle('small',fontName='Drive',fontSize=8,leading=11,textColor=MUTED,spaceAfter=6),
 'h2':ParagraphStyle('h2',fontName='DriveBold',fontSize=12,leading=16,textColor=INK,spaceBefore=9,spaceAfter=7),
 'cell':ParagraphStyle('cell',fontName='Drive',fontSize=8.5,leading=12,textColor=INK),
 'head':ParagraphStyle('head',fontName='DriveBold',fontSize=8.5,leading=12,textColor=colors.white),
 'mono':ParagraphStyle('mono',fontName='DriveMono',fontSize=8.5,leading=12,textColor=INK,spaceAfter=8,splitLongWords=True),
}
def P(t,style='body'):return Paragraph(t,S[style])
def H(t):return P(t,'h2')
def note(title,text):
 tab=Table([[P('<b>'+title+'</b><br/>'+text)]],colWidths=[W]);tab.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,-1),PALE),('LINEBEFORE',(0,0),(0,-1),3,ORANGE),('LEFTPADDING',(0,0),(-1,-1),12),('RIGHTPADDING',(0,0),(-1,-1),12),('TOPPADDING',(0,0),(-1,-1),10),('BOTTOMPADDING',(0,0),(-1,-1),7)]));return tab
def table(head,rows,widths=None):
 data=[[P(escape(str(x)),'head') for x in head]]+[[P(escape(str(x)),'cell') for x in row] for row in rows]
 tab=Table(data,colWidths=widths or [W/len(head)]*len(head),repeatRows=1,hAlign='LEFT')
 tab.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),BLACK),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,LIGHT]),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),8),('RIGHTPADDING',(0,0),(-1,-1),8),('TOPPADDING',(0,0),(-1,-1),6),('BOTTOMPADDING',(0,0),(-1,-1),6),('LINEBELOW',(0,0),(-1,0),1,ORANGE)]));return tab
def steps(items):
 tab=Table([[P(f'<font color="#F57819"><b>{i+1:02}</b></font>'),P(t)] for i,t in enumerate(items)],colWidths=[30,W-30]);tab.setStyle(TableStyle([('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),0),('RIGHTPADDING',(0,0),(-1,-1),6),('TOPPADDING',(0,0),(-1,-1),2),('BOTTOMPADDING',(0,0),(-1,-1),3)]));return tab
def image(name,w=330):
 p=A/name;im=PILImage.open(p);return Image(str(p),width=w,height=w*im.height/im.width,hAlign='CENTER')
def shots(*names):
 w=(W-12*(len(names)-1))/len(names);row=[image(n,w) for n in names];tab=Table([row],colWidths=[W/len(names)]*len(names));tab.setStyle(TableStyle([('LEFTPADDING',(0,0),(-1,-1),0),('RIGHTPADDING',(0,0),(-1,-1),6),('TOPPADDING',(0,0),(-1,-1),3),('BOTTOMPADDING',(0,0),(-1,-1),5)]));return tab

pages=[]
def page(title,subtitle,flows,section='OPERAÇÃO'):pages.append({'title':title,'subtitle':subtitle,'flows':flows,'section':section})
page('Conheça o seu DRIVE','O que está disponível nesta entrega e como interpretar os dados.',[
 P('O EPROJECTS DRIVE reúne painel OBD2, Racing, leitura de falhas, Freeze Frame, consulta de quilometragem, alertas, perfis, viagens, economia e agenda de manutenção. Este manual descreve o <b>firmware 1.0.20 com a IHM 1.0.14</b>.'),
 table(['Camada','O que faz'],[['Controlador','Conecta ao adaptador, consulta o veículo, calcula estimativas e desenha os avisos dinâmicos.'],['Nextion','Exibe a interface e recebe os toques. Modelo do projeto: NX4832T035_011R, 480 x 320, 16 MB.'],['Adaptador OBD2','Traduz a comunicação com a ECU. O modelo já utilizado no projeto é o USCAN PRO.'],['Veículo','Determina quais sensores, falhas e registros estão acessíveis. O suporte varia por ECU, ano e motorização.']],[95,W-95]),
 H('Três tipos de informação'),P('<b>Lida da ECU:</b> valor devolvido pelo veículo. <b>Estimada:</b> cálculo do DRIVE, como distância integrada pela velocidade. <b>Simulada:</b> exemplo do Modo Teste. Consulte a origem antes de comparar resultados.'),
 note('Limites desta versão','Pressão de óleo real, varredura proprietária de ABS/painel/airbag, limpeza individual de DTC, data original da falha por comandos OEM, Wi-Fi/OTA e cartão SD externo não estão implementados. Os controles existentes não substituem um scanner de cobertura completa.'),
 P('A consulta de quilometragem lê A6 e F4A6 quando respondidos e separa as distâncias parciais. Não declara que todos os módulos foram examinados.','small')
],'COMEÇAR')
page('Hardware e alimentação','Ligações do conjunto utilizado no projeto.',[
 table(['Ligação','Destino'],[['TX do Nextion','GPIO16 do controlador (RX)'],['RX do Nextion','GPIO17 do controlador (TX)'],['GND do Nextion','GND comum ao controlador e à alimentação'],['Alimentação do Nextion','Fonte de 5 V estável e dimensionada para a tela'],['Controlador','ESP32 clássico com Bluetooth SPP e BLE; firmware não destinado a S2/S3/C3']],[165,W-165]),
 H('Antes de ligar'),steps(['Confira os nomes impressos na placa; a numeração física varia entre fabricantes. Cruze TX com RX e mantenha GND comum.','Verifique os níveis lógicos. O projeto espera TX do Nextion em TTL de 3,3 V. Use conversão adequada se a unidade apresentar TX de 5 V.','Use alimentação estável para a tela. Queda de tensão pode causar reinício, perda de comunicação e interrupção do upload.','No veículo, use alimentação regulada, protegida e apropriada ao ambiente automotivo. Não conecte a linha de 12 V diretamente aos pinos de 5 V ou 3V3.']),
 note('Modelo e taxa serial','A UART do projeto opera em 115200 bps. A velocidade USB usada para gravar o controlador e a velocidade da tela são configurações diferentes.'),
 P('A imagem, cor ou conector USB de uma placa não confirma seu chip. Para Bluetooth clássico SPP, mantenha um ESP32 clássico compatível com o projeto.','small')
],'INSTALAÇÃO')
page('Instalar o firmware','Atualização da unidade principal sem apagar as configurações.',[
 steps(['Extraia <b>todo o ZIP</b> em uma pasta. Não abra apenas o arquivo .ino de dentro do arquivo compactado.','Conecte o controlador ao computador e identifique sua porta: COM5, COM6, COM7 etc. Feche Monitor Serial, Plotter e outras janelas que usem essa porta.','Execute <b>GRAVAR_UNIDADE.cmd COM7</b>, substituindo COM7 pela porta real. O utilitário depende do Arduino CLI configurado no ambiente do projeto.','Como alternativa, abra firmware/NextionBluetooth/NextionBluetooth.ino no Arduino IDE, mantendo todos os .h e .cpp na mesma pasta. Selecione ESP32 Dev Module, core Espressif 3.3.2 e Huge APP (3MB No OTA).','Ao concluir a gravação, reinicie e confira a versão em Ajustes &gt; Central do Sistema. A versão 1.0.20 utiliza a IHM 1.0.14 existente.']),
 table(['Arquivo compilado','Finalidade'],[['NextionBluetooth.ino.bin','Programa principal.'],['NextionBluetooth.ino.bootloader.bin','Inicialização da placa.'],['NextionBluetooth.ino.partitions.bin','Tabela de partições do pacote.']],[235,W-235]),
 note('Preservar dados','Em uma unidade existente, não use erase flash nem merged.bin como método de atualização. O utilitário do pacote usa os binários nos locais apropriados; a área de configurações deve ser preservada.'),
 P('Nesta atualização basta gravar o controlador. Uma unidade nova também precisa receber o TFT compatível no Nextion. A gravação do controlador não instala a interface da tela.','small')
],'INSTALAÇÃO')
page('Conectar ao veículo','Pareamento, início automático e recuperação da conexão.',[
 shots('previa_1_0_14_bluetooth.png','previa_1_0_14_config.png'),
 steps(['Conecte o adaptador à tomada OBD2 e coloque a ignição na condição necessária para a ECU responder.','Na tela Bluetooth, toque Buscar, selecione o aparelho e toque Conectar. Use o modo correto: Clássico/SPP ou BLE/GATT.','Em Ajustes &gt; Bluetooth, configure PIN e modo conforme o adaptador. Os PINs disponíveis na interface são 1234, 0000 e 123456; não são a senha da atualização.','Após conectar, o DRIVE abre o painel e inicia a leitura. Bluetooth conectado ainda não significa que a ECU respondeu aos comandos OBD2.']),
 H('Ao ligar novamente'),P('Com um adaptador salvo e reconexão automática habilitada, aparece a tela de carregamento. Se conectar, abre o painel. Depois de cinco segundos sem sucesso, retorna ao Bluetooth e cancela a tentativa automática. A biblioteca de rádio pode precisar de alguns segundos adicionais para encerrar a operação pendente.'),
 note('Sem dados após conectar','Abra o Monitor para conferir identificação, comandos recusados, protocolo e respostas. Um adaptador ELM327 pode parear por Bluetooth e ainda não conseguir ler o veículo.'),
 P('Figuras: interface base, com valores ilustrativos.','small')
],'CONECTIVIDADE')
page('Navegar pelas telas','Uma rota para cada tarefa, mantendo o estilo atual.',[
 image('previa_1_0_14_menu.png',330),
 table(['Você quer...','Abra...'],[['Ver os indicadores','Painel'],['Escolher nome e seleção do painel','Perfis / Escolher indicadores'],['Cronometrar aceleração','Racing'],['Ler falhas, Freeze Frame e KM','Diagnóstico'],['Ver a comunicação','Monitor'],['Configurar limites e visual','Ajustes / Alertas / Aparência'],['Controlar consumo e revisões','Economia / Manutenção'],['Atualizar ou conferir versão','Ajustes / Central do Sistema']],[215,W-215]),
 P('As telas de operação exigem uma conexão ou o Modo Teste. Ajustes e a atualização continuam acessíveis sem conectar ao Bluetooth. Com a sessão conectada, o retorno normal é ao painel; a tela Bluetooth pode ser aberta explicitamente pelos Ajustes.','small')
])
page('Painel adaptativo','De um cartão grande a duas páginas com até doze indicadores.',[
 shots('previa_1_0_14_painel2.png','previa_1_0_14_sensores.png'),
 steps(['Abra a seleção de indicadores. Percorra as páginas, marque os sensores desejados e toque Aplicar.','É possível escolher até 12 indicadores por painel. A tela exibe no máximo seis por página; arraste para o lado ou use as setas para alternar quando houver mais de seis.','Com um indicador, ele ocupa a área principal. Com dois a seis, o espaço é dividido conforme a quantidade.','Sensores sem suporte confirmado ficam com menos destaque e bloqueados para novas escolhas durante a sessão real. Um item previamente salvo pode permanecer no perfil com indicação de indisponibilidade.']),
 H('Como ler os estados'),table(['Estado','Significado'],[['Valor numérico','Existe amostra válida. Zero é uma leitura, não um substituto para ausência.'],['---','Ainda não há amostra válida ou a leitura está indisponível.'],['SEM PID','O suporte consultado não confirmou o indicador.'],['SEM INFO','A capacidade do sensor ainda não foi confirmada.']],[90,W-90]),
 P('A taxa de atualização depende da ECU, do protocolo, do adaptador e dos sensores escolhidos. Temperaturas são consultadas em intervalos maiores; sensores sem resposta recebem recuo entre tentativas.','small')
])
catalog=json.loads((ROOT/'signals.json').read_text(encoding='utf-8'))
descriptions=['Giro do motor.','Velocidade informada pela ECU.','Temperatura do líquido de arrefecimento.','Depende de sensor e suporte da ECU.','Ar na admissão.','Posição da borboleta.','Carga calculada pela ECU.','Pressão absoluta; inclui a atmosfera.','Tensão informada pela ECU.','Massa de ar; não é pressão.','Avanço de ignição.','Nível informado; pode ser filtrado.','Tempo de funcionamento do motor.','Pressão de combustível de baixa linha, se disponível.','Temperatura ambiente externa.','MAP menos pressão atmosférica válida.','Pressão do rail; não equivale à baixa linha.','Correção curta de mistura, banco 1.','Correção longa de mistura, banco 1.','Posição alternativa de borboleta.','Posição de pedal D.','Posição de pedal E.','Comando de recirculação EGR.','Erro de EGR.','Comando de purga EVAP.','Temperatura do catalisador, banco 1.','Temperatura do catalisador, banco 2.','Vazão horária de combustível.','Pressão atmosférica absoluta.','Distância percorrida com a MIL; não é odômetro.','Somente catálogo e Modo Teste; leitura OEM real pendente.']
for part,(start,end) in enumerate([(0,16),(16,31)]):
 rows=[[catalog[i]['label'],catalog[i]['unit'],descriptions[i]] for i in range(start,end)]
 page('Catálogo de indicadores '+str(part+1)+'/2','Disponibilidade confirmada por veículo, sem preencher ausências com simulação.',[
  table(['Indicador','Unidade','Interpretação'],rows,[118,58,W-176]),Spacer(1,10),note('Unidades corretas','Pressões usam bar ou bar abs. MAF mede fluxo em g/s, e consumo horário usa L/h. A presença do nome na lista não garante que o veículo entregue a medição.')
 ],'REFERÊNCIA DO PAINEL')
page('Perfis e troca de cartões','Salvar o seu painel e trocar um item sem refazer a seleção.',[
 shots('previa_1_0_14_perfis.png','previa_1_0_14_nome.png'),
 H('Perfis nomeados'),steps(['Abra Perfis, selecione um espaço livre e toque Novo. Informe um nome de até 16 letras, números ou espaços, sem acentos.','Salve e escolha os indicadores. Ao terminar, toque Aplicar e use o perfil desejado. Há seis espaços de perfil.','Para mudar o nome, selecione o perfil e abra Nome. A exclusão exige confirmação pela repetição do comando indicado na tela.']),
 H('Trocar pelo cartão'),P('Segure o cartão por <b>dois segundos</b>, sem arrastar. Escolha o substituto e toque Aplicar. A posição, os outros cartões e a página atual são preservados. Voltar descarta a escolha. O seletor identifica o item atual e impede duplicatas.'),
 note('O que é salvo','A seleção e a ordem acompanham o perfil ativo. No Painel livre, são gravadas como configuração livre. A troca não habilita sensores que a ECU não disponibiliza.')
])
page('Estatísticas por indicador','Atual, máximo, mínimo e média da sessão.',[
 image('ESTATISTICAS_1_0_16_PREVIA.png',W),
 steps(['Toque rapidamente em um cartão do painel para abrir a janela de estatísticas.','Consulte o valor atual, os extremos e a média das amostras válidas recebidas na sessão.','Use a ação de zerar somente se quiser iniciar uma nova amostragem daquele indicador. A confirmação é individual.','Feche a janela para retornar ao painel. A leitura continua enquanto as estatísticas são exibidas.']),
 table(['Gesto','Resultado'],[['Toque curto','Abre as estatísticas.'],['Pressão de 2 segundos','Abre a substituição do indicador.'],['Arrastar lateralmente','Alterna as páginas do painel.']],[150,W-150]),
 note('Escopo das estatísticas','Os bancos de dados reais e simulados são separados. Esses valores descrevem a sessão atual e não equivalem a um histórico permanente de todas as viagens.'),
 P('Prévia ilustrativa da janela; números usam os recursos existentes da interface.','small')
])
page('Racing: preparar e medir','Cronometragem baseada nas amostras de velocidade OBD2.',[
 image('previa_1_0_14_racing.png',330),
 steps(['Abra Racing e aguarde amostras válidas de velocidade.','Pare completamente. READY verde exige velocidade zero confirmada; NOT READY indica que a condição de partida ainda não foi atendida.','Ao sair do zero confirmado, a medição começa automaticamente. O firmware interpola os cruzamentos entre as amostras disponíveis.','Consulte os tempos e reprepare uma tentativa pelo comando Rearmar. Sair retorna ao painel normal.']),
 note('Onde usar e precisão','Realize testes de desempenho somente em local apropriado e controlado. Os resultados dependem da velocidade reportada pela ECU, da frequência de consulta e das lacunas; não substituem um cronômetro de pista ou instrumento GPS dedicado.'),
 P('Uma interrupção longa ou um salto incompatível na velocidade invalida a tentativa. Abrir consultas de diagnóstico também pode interromper a medição; faça isso antes ou depois da tentativa.','small')
])
page('Racing: tempos e shift lights','Histórico de resultados e referência visual de rotação.',[
 shots('previa_1_0_14_tempos.png','previa_1_0_14_racing.png'),
 table(['Medição','Observação'],[['0-60 e 0-100 km/h','Partida a partir do zero confirmado.'],['100-200 km/h','Trecho lançado entre os limiares.'],['1/8 e 1/4 de milha','Distância estimada pela integração da velocidade OBD.'],['Último e melhor','Registros guardados por categoria; consulte Tempos.']],[155,W-155]),
 H('Luzes de troca'),P('As seis luzes acendem progressivamente com o aumento do giro e permanecem acesas até o giro cair. O alvo padrão é 6.000 rpm. Na personalização, o alvo pode ser ajustado dentro da faixa aceita pelo projeto. Ele é uma referência visual, não o limite mecânico do motor.'),
 H('Zerar e apagar'),P('Zerar/rearmar uma tentativa e limpar o histórico são ações diferentes. Na tela Tempos, a limpeza exige confirmação. Leia o comando exibido antes de tocar novamente.'),
 P('Os exemplos das figuras não são resultados de teste do seu veículo.','small')
])
page('Ler e compreender as falhas','O código aponta uma condição detectada; não determina sozinho a peça defeituosa.',[
 image('previa_1_0_14_diagnostico.png',300),
 steps(['Abra Diagnóstico e toque Ler falhas. Durante a consulta, a tela permanece disponível; o canal de leitura é reservado à operação de diagnóstico.','Percorra Confirmados, Pendentes e Permanentes. Use as setas para navegar e toque em um código para abrir os detalhes.','Confira código, descrição e ECU de origem. A base de descrições do projeto cobre alguns códigos comuns; os demais pedem a definição no manual do veículo.','No detalhe, abra Freeze Frame para os dados gravados. Na lista, o botão KM abre a consulta de quilometragem.']),
 table(['Categoria','Como interpretar'],[['Confirmado','Código confirmado pela ECU. Não significa necessariamente defeito presente neste exato instante.'],['Pendente','Condição ainda em avaliação; não é sinônimo de componente condenado.'],['Permanente','Código retido segundo os critérios da ECU. A limpeza geral não o remove à força.']],[94,W-94]),
 P('Figura da interface base. Na versão 1.0.20, a área superior esquerda tem os atalhos Apagar e KM.','small')
])
page('Freeze Frame','Um registro do evento, separado dos valores ao vivo.',[
 image('FREEZE_FRAME_1_0_20_PAGINA_1.png',330),
 P('<b>Caminho:</b> Diagnóstico &gt; código &gt; Freeze Frame / dados da falha. As três primeiras páginas trazem até 15 campos da ECU; a quarta contém metadados e a distinção das datas.'),
 P('A consulta implementa o serviço OBD2 02, frame padrão 00. Primeiro confere o código dono do registro e a ECU. Se o frame pertencer a outra falha, o DRIVE informa isso e não o apresenta como se fosse da falha selecionada.'),
 P('Use Próximos, Anterior, Consultar e Voltar. Cancelar encerra a consulta em andamento. A leitura normal retoma se estava ativa e o formato do adaptador puder ser restaurado.'),
 note('Sem registro não é falha do display','A ECU pode guardar somente um frame, não devolver todos os sensores ou não ter registro para aquele código. --- indica ausência de dado válido. Valores estáticos são esperados: trata-se de um registro, não de uma tela ao vivo.'),
 P('As prévias são renderizações de testes de software, com valores ilustrativos.','small')
])
page('Datas e KM do evento','Não confundir quando a falha ocorreu com quando ela foi consultada.',[
 table(['Campo','Origem e limite'],[['Data e hora da falha / ECU','O serviço genérico implementado não fornece uma data/hora universal. Nesta versão, o campo indica Sem dado genérico; decodificações específicas de montadoras ainda não foram implementadas.'],['Visto pelo DRIVE','Data manual confirmada no aparelho, associada ao código e à ECU durante a sessão atual. Não é a data original de ocorrência.'],['KM no evento / ECU','Consulta opcional Mode 02 A6. Só mostra valor quando ele vem do frame da mesma ECU e falha; não copia o odômetro atual.'],['Fonte da data DRIVE','Identifica a confirmação manual ou a simulação. Sem data confirmada, não inventa uma data.']],[145,W-145]),
 H('Confirmar a data do aparelho'),steps(['Abra Manutenção &gt; Veículo. Toque Data atual.','Informe a data no formato DDMMaaaa e salve. Confira a data a cada partida; o período sem alimentação não é medido por um relógio de calendário independente nesta versão.','Consulte novamente as falhas para permitir o registro de uma observação com data válida. O DRIVE não retroage essa data à ocorrência original.']),
 note('Sessão atual','A associação por código e ECU fica em RAM. É descartada quando a conexão é substituída/encerrada e ao alternar o Modo Teste. Não há histórico permanente de datas de DTC nesta entrega.'),
 P('O carro pode possuir registros OEM mais detalhados; isso não significa que o protocolo genérico consultado os tenha disponibilizado.','small')
])
page('Consultar a quilometragem','Leituras identificadas por ECU, com totais e parciais em abas distintas.',[
 image('QUILOMETRAGEM_1_0_20_PREVIA.png',W),
 steps(['Na lista de falhas, toque KM. Aguarde o término da consulta.','Em Totais, confira as respostas de odômetro A6 e F4A6, quando disponíveis. Cada linha informa a ECU e o serviço que originou o número.','Toque Parciais para ver distância desde a limpeza de DTC e distância com a MIL. Esses números não são odômetros totais.','Use a seta de página para percorrer as respostas. Consultar inicia uma leitura nova; Cancelar interrompe; Voltar retorna ao diagnóstico.']),
 note('Cobertura real','A versão consulta 01A6, 22F4A6 em CAN, 0131 e 0121 nas ECUs que responderem pelo canal atual. Não faz uma varredura proprietária universal de painel, ABS, airbag, câmbio e todos os demais módulos.'),
 P('A consulta é somente leitura. Os resultados não alteram a quilometragem da ECU nem substituem automaticamente o valor manual da agenda de manutenção.','small')
])
page('Interpretar diferenças de KM','Conferência de origem e contexto antes de tirar conclusões.',[
 table(['Você vê...','O que significa'],[['ECU 7E8 / A6 e ECU 7E8 / F4A6','Dois serviços da mesma origem. Não são necessariamente dois módulos independentes.'],['Duas ECUs com números diferentes','Confira se ambos são totais e usam a mesma unidade. Diferenças podem ter outras causas, como troca ou forma de atualização do módulo.'],['240 km após limpar','Distância parcial desde uma limpeza; não equivale à quilometragem de vida do veículo.'],['0 km com MIL','Pode ser uma resposta válida de distância parcial zero. Não é ausência de resposta.'],['Sem odômetro total recebido','Os serviços consultados não devolveram um total válido. Não prova que o veículo não armazene o dado em outro protocolo.']],[190,W-190]),
 H('Uma conferência útil'),steps(['Compare os totais identificados com o painel do veículo e com registros de manutenção.','Guarde a identificação da ECU e o tipo de leitura junto com o número. Não compare um total com um parcial.','Se houver divergência relevante, consulte um equipamento com cobertura específica do veículo e investigue o histórico do módulo.']),
 note('Sem conclusão automática','O DRIVE não rotula a quilometragem como verdadeira, adulterada ou comprovada. Esta consulta é uma ferramenta de conferência e não um laudo de integridade do veículo.')
])
page('Apagar falhas','Uma operação na ECU, com confirmação e condições verificadas.',[
 steps(['Na lista de Diagnóstico, toque Apagar. Leia o aviso e mantenha a ignição ligada, o motor desligado e o veículo parado.','Confirme somente quando desejar a limpeza geral OBD2. O firmware exige respostas recentes de RPM zero e velocidade zero. Se não confirmar as condições, bloqueia a operação.','O comando 04 é enviado uma vez. O DRIVE só considera confirmado quando recebe a resposta positiva da ECU; em seguida reconsulta as falhas.','Se não houver confirmação, confira o Monitor. O comando de limpeza não é repetido automaticamente depois de timeout.']),
 table(['Efeito','O que esperar'],[['Códigos e registros','A limpeza pode remover DTCs de emissões, Freeze Frame e outros dados associados.'],['Monitores de emissões','Podem voltar a não concluídos e exigir novos ciclos de condução.'],['Permanentes','Dependem dos critérios e testes da ECU.'],['Defeito físico','Não é corrigido pela exclusão do código.'],['Escopo','A limpeza individual selecionada e a limpeza universal de ABS/airbag não estão implementadas.']],[125,W-125]),
 note('Guarde as informações antes','Consulte os dados necessários antes de apagar. A cópia do Freeze Frame e os resultados da consulta não são um arquivo permanente de diagnóstico nesta versão. No Modo Teste, a limpeza é apenas simulada.')
])
page('Alertas e central de avisos','Limites configuráveis, confirmação e histórico de condições.',[
 shots('previa_1_0_14_alertas.png','previa_1_0_14_alertcfg.png'),
 P('Abra Ajustes &gt; Alertas, selecione a condição e configure ativação, limite e nível. Salve a regra. Os limites devem ser escolhidos conforme o motor e a aplicação; os valores padrão são referências de configuração, não recomendações mecânicas universais.'),
 table(['Condições disponíveis','Comportamento'],[['Temperatura do motor e do óleo','Limites superiores, se houver medição válida.'],['Turbo, rotação e velocidade','Dependem do suporte e de dados recentes.'],['Tensão baixa e alta','Os limites mínimo e máximo precisam ser coerentes.'],['Sem dados','Avisa ausência de amostras quando a leitura era esperada.']],[215,W-215]),
 P('A central de avisos separa condições ativas e histórico. Reconhecer um aviso muda seu estado visual, mas não apaga uma falha da ECU nem corrige a condição que o gerou.'),
 note('Durante consultas','Consultas de DTC, Freeze Frame e KM reservam o canal de comunicação. O controle de alertas é pausado durante essas operações para evitar tratar a pausa intencional como ausência inesperada de dados.')
])
page('Personalização','Aparência e organização vinculadas ao seu painel.',[
 shots('previa_1_0_14_aparencia.png','previa_1_0_14_ordem.png'),
 steps(['Abra Aparência nos Ajustes. Escolha a cor de destaque e os níveis de brilho diurno e noturno.','Ajuste o modo visual, o aspecto compacto e a referência de rotação das shift lights conforme as opções disponíveis.','Use Prévia para conferir a combinação antes de salvar. Os valores mostrados na prévia são ilustrativos.','Em Ordem, selecione um indicador e mova-o para a posição desejada. Salve para manter a organização do perfil.']),
 P('O painel compacto reduz detalhes visuais; ele não muda a unidade física dos dados. MAP continua em bar absoluto, turbo relativo em bar e MAF em g/s.'),
 note('Salvar ou descartar','As telas de edição trabalham com um rascunho. Use Salvar/Aplicar para confirmar. Cancelar ou sair da edição descarta o rascunho, conforme a ação indicada na própria tela.'),
 P('A configuração visual usa os recursos existentes da IHM. Esta revisão não instala um novo tema gráfico nem modifica os arquivos HMI/TFT.','small')
])
page('Viagens e economia','Distâncias e consumo estimados a partir das amostras disponíveis.',[
 shots('previa_1_0_14_viagens.png','previa_1_0_14_economia.png'),
 H('Histórico de viagens'),P('O DRIVE acompanha a velocidade recebida e integra a distância observada. A tela Viagens permite salvar a atual e iniciar uma nova. O histórico mantém até 20 registros, com duração observada, tempo em movimento, distância, máximos e indicação de lacunas/interrupção.'),
 H('Economia'),P('Configure capacidade do tanque, preço por litro, unidade de consumo e referência opcional. O cálculo depende de velocidade e vazão de combustível válidas e próximas no tempo. Se o carro não fornecer a vazão necessária, alguns resultados ficarão indisponíveis.'),
 table(['Número exibido','Interpretação'],[['Distância de viagem','Estimativa do período observado; não é odômetro da ECU.'],['Consumo / autonomia','Estimativas conforme sensores e configurações disponíveis.'],['Lacunas','Períodos sem dados não são preenchidos como se tivessem sido observados.']],[145,W-145]),
 note('Zerar média','Zerar as médias de economia e registrar uma nova viagem são operações distintas. A confirmação de uma não implica limpar a agenda de manutenção ou os códigos do carro.')
])
page('Agenda de manutenção','Oito serviços, intervalos por KM e por meses.',[
 shots('previa_1_0_14_manutencao.png','previa_1_0_14_veiculo.png'),
 steps(['Abra Manutenção &gt; Veículo. Informe e confira data e quilometragem do painel do carro.','Selecione um serviço, ajuste o nome e informe a última manutenção, o intervalo em KM e/ou meses. Use os valores recomendados para o veículo.','Configure quanto antes deseja receber lembretes por distância e por dias.','Após executar a manutenção, registre o serviço na interface. A função atualiza o registro local; não reseta automaticamente a manutenção da ECU.']),
 table(['Estado','Significado'],[['Desativado','Serviço sem intervalo ativo.'],['Conferir dados','Faltam referências confirmadas para calcular o prazo.'],['Em dia / Próximo / Vencido','Situação calculada com os dados locais disponíveis.']],[150,W-150]),
 note('Data e odômetro locais','Confira as referências a cada partida. A contagem observada pode avançar enquanto ligado; o tempo desligado não é medido por um RTC independente. O total lido na consulta de KM não substitui automaticamente a referência manual.')
])
page('Modo Teste','Experimente a interface sem ligar o conjunto ao carro.',[
 image('previa_1_0_14_teste.png',310),
 steps(['Abra Ajustes &gt; Modo Teste e ative a simulação. Aguarde a confirmação de que a conexão real foi encerrada.','Escolha as opções de valores disponíveis e navegue pelo painel, Racing, alertas, viagens e economia.','No Diagnóstico, toque Ler falhas. A P0300 possui Freeze Frame ilustrativo; a outra falha permite experimentar a ausência de registro.','Toque KM para comparar os totais e parciais simulados. Desative o Modo Teste antes de voltar ao veículo.']),
 note('Separação de dados','As amostras simuladas não são enviadas à ECU. Estatísticas e bancos temporários de Racing, viagens, economia e manutenção são separados/restaurados conforme o fluxo do teste. Não use o teste para avaliar a saúde real do carro.'),
 P('Perfis, aparência e configurações que você editar continuam sendo ajustes do aparelho. A separação dos dados simulados não deve ser interpretada como um modo de descartar toda mudança de configuração.','small')
])
page('Monitor e Central do Sistema','Identifique o estágio de uma falha antes de mudar a instalação.',[
 shots('previa_1_0_14_monitor.png','previa_1_0_14_sistema.png'),
 table(['Indicação','Para que serve'],[['TX / RX','Comando enviado ao adaptador e resposta recebida.'],['ELM / ECU / PID','Etapas de inicialização, capacidades e sensores sem dados.'],['PERF','Taxa de consultas, valores e tempo de resposta.'],['DTC / FREEZE','Andamento de consultas de falhas e registros.'],['Central do Sistema','Versão do principal e IHM, adaptador, protocolo, resposta e tempo ligado.']],[135,W-135]),
 P('Pausar visualmente o Monitor congela a exibição, não a leitura normal. Limpar o Monitor remove o registro visual local; não apaga falhas do veículo.'),
 H('Se estiver lento'),P('Compare o protocolo, a latência e os PIDs que não respondem. Reduza temporariamente a seleção e desative funções de fundo desnecessárias para isolar o efeito. Não atribua a lentidão apenas ao combustível ou à marca sem examinar as respostas.'),
 P('As melhorias de temporização da 1.0.18 foram mantidas. O desempenho específico nas Ranger citadas e no ELM azul ainda depende de validação física.','small')
])
page('Atualizar a interface Nextion','Modo de manutenção protegido e envio pelo Editor.',[
 shots('previa_1_0_14_senha.png','previa_1_0_14_atualizar.png'),
 steps(['Abra Ajustes &gt; Atualizar, mesmo sem conectar ao Bluetooth. Informe a senha da unidade. <b>Senha configurada nesta entrega: 1812.</b>','Entre no modo de atualização e aguarde a indicação de pronto. Esse modo reserva o conjunto para o envio; a operação OBD normal é interrompida.','No computador, feche o Monitor Serial. No Nextion Editor, abra o HMI correto, compile e selecione a porta USB da unidade e 115200 bps.','Inicie o envio e mantenha a alimentação estável até a confirmação. Ao concluir, confirme na tela para reiniciar o controlador e tentar reconectar ao último adaptador.']),
 note('Para a versão 1.0.20','A IHM continua na versão 1.0.14. Não é necessário reenviar o Nextion para instalar as funções novas desta revisão; basta atualizar o controlador.'),
 P('Reiniciar o controlador interrompe o enlace Bluetooth e depois tenta reconectá-lo. Não é uma conexão física que permanece ativa durante o reinício.','small')
],'ATUALIZAÇÃO E SUPORTE')
page('Recuperar sem conseguir abrir a tela','Autorizar a ponte pelo USB quando a interface não está acessível.',[
 steps(['Mantenha o firmware DRIVE instalado no controlador. Conecte o USB e identifique a porta correta. Feche janelas de Upload e Monitor Serial.','Execute LIBERAR_ENVIO.cmd e informe a COM encontrada. O utilitário aceita também LIBERAR_ENVIO.cmd -Porta COM7.','Informe a senha. Aguarde a confirmação de autorização e liberação da porta. Depois abra o Upload do Nextion Editor na mesma COM, a 115200.','Se for necessário usar o console manual, envie o comando de recuperação autorizado abaixo com nova linha. Em seguida feche o Monitor e siga o envio do TFT compatível.']),
 P('RECUPERAR:115200:1812','mono'),
 P('A autorização pelo USB depende de o firmware do controlador estar respondendo. Se ele ainda não estiver instalado na placa nova, grave-o primeiro. A recuperação não dispensa uma alimentação e ligação serial corretas.'),
 table(['Situação','Ação inicial'],[['Upload interrompido / Writing DATA','Libere a COM e recupere o envio completo. Não conte com o menu da IHM se a gravação ficou incompleta.'],['File version is too low','Confira a compatibilidade do Editor/TFT e do dispositivo. Não substitua o arquivo por um TFT de outro modelo.'],['Connection failed','Confira modo de atualização, COM exclusiva, alimentação e UART.']],[170,W-170]),
 P('O slot microSD da tela Basic pode instalar um TFT previamente preparado. Ele não oferece ao controlador um disco remoto para armazenar arquivos. Atualização automática pela internet/SD externo não foi implementada.','small')
],'ATUALIZAÇÃO E SUPORTE')
page('Resolver problemas comuns','Uma checagem objetiva para cada sintoma.',[
 table(['Sintoma','O que conferir'],[['Config.h não encontrado','Extraia o pacote inteiro; mantenha .ino, .h e .cpp na mesma pasta.'],['COM6 não existe','A porta pode ter mudado. Use a COM atualmente identificada e passe-a ao utilitário.'],['Porta ocupada','Feche Monitor Serial, Plotter, Upload do Editor e outros programas que abriram a mesma porta.'],['Controlador não entra em gravação','Confira placa e cabo de dados. Em placas compatíveis, segure BOOT e pulse EN/RESET para entrar no modo de download. Se continuar sem sincronismo, investigue o caminho serial.'],['Tela sem resposta','Confira alimentação, GND comum, TX/RX cruzados, baud e firmware ativo.'],['Bluetooth conecta; sem dados','Veja no Monitor a inicialização ELM, o primeiro comando recusado e a resposta da ECU.'],['Indicador cinza / SEM PID','A disponibilidade real não foi confirmada. Não habilite um número simulado como substituição.'],['Freeze Frame não aparece','Pode faltar registro, pertencer a outra falha/ECU ou não ser exposto pelo serviço genérico.'],['KM não aparece','Os serviços consultados podem não ser suportados; módulos OEM não foram varridos universalmente.'],['Data não confirmada','Ajuste a data em Veículo e consulte novamente as falhas.'],['Racing invalida a tentativa','Confira frequência, lacunas e consistência da velocidade.'],['Atualização parece travada','Confira o progresso real e a exclusividade da COM; preserve a alimentação e use a recuperação quando necessária.']],[152,W-152]),
 P('Anote versão do DRIVE, modelo do adaptador, veículo/ano/motor, protocolo e mensagens do Monitor ao investigar uma falha.','small')
],'ATUALIZAÇÃO E SUPORTE')
page('Armazenamento e persistência','O que fica salvo, o que depende da sessão e o que ainda precisa de teste.',[
 table(['Informação','Comportamento'],[['Perfis e aparência','Guardados localmente no controlador.'],['Pareamento / último adaptador','Usados nas tentativas de reconexão, conforme as configurações.'],['Racing / viagens / agenda','Registros locais conforme a função; interrupções podem gerar dados parciais.'],['Estatísticas dos indicadores','Da sessão atual.'],['DTC, Freeze Frame, KM e datas de observação','Consulta/cópia da sessão; não são um arquivo permanente de laudos.'],['IHM 1.0.14','TFT de 16.373.288 bytes para o Nextion de 16 MiB; margem aproximada de 394 KiB.'],['Cartão / nuvem','Não ampliam automaticamente a memória de interface. O fluxo de OTA/SD externo ainda não está implementado.']],[180,W-180]),
 H('Validação da entrega'),P('O pacote contém binários compilados, fontes completos, testes e manifesto com hashes SHA-256. Foram verificados parsers, origem das respostas, separação real/simulado, interface, cancelamentos e regressões em software.'),
 note('Validação física pendente','Compilação e testes simulados não garantem ausência de bugs nem cobertura de todos os veículos. Esta revisão não foi enviada ao seu aparelho nem validada no veículo durante sua preparação. Confira a operação no conjunto real antes de confiar nos resultados para uma decisão de manutenção.')
],'REFERÊNCIA')
page('Glossário e referências','Termos usados na interface e documentos de apoio.',[
 table(['Termo','Significado'],[['ECU / módulo','Unidade eletrônica que responde por um sistema do veículo.'],['DTC','Código de falha de diagnóstico.'],['MIL','Luz indicadora de falha do sistema de emissões.'],['PID / DID','Identificadores de dados nos protocolos consultados.'],['Freeze Frame','Conjunto de condições gravadas pelo veículo em associação a uma falha.'],['CAN / SPP / BLE','Respectivamente barramento do carro e modos de comunicação Bluetooth.'],['MAP / MAF','Pressão absoluta do coletor / fluxo de massa de ar.'],['bar abs / bar relativo','Pressão absoluta / pressão em relação à atmosfera.'],['F4A6 / A6','Identificadores usados nesta versão para consultar odômetro quando respondidos.']],[130,W-130]),
 H('Documentação de referência'),
 P('ELM327 - comandos e efeitos da limpeza: <link href="https://www.elmelectronics.com/wp-content/uploads/2017/01/ELM327DS.pdf" color="#C55A0A">elmelectronics.com - ELM327DS</link>.','small'),
 P('Snap-on - modos OBD2 e Freeze Frame: <link href="https://www.snapon.com/DiagnosticsManuals/Help/OBDII/Content/Common/Help%20Topics/OBD/OBDII%20Service%20Modes.htm" color="#C55A0A">snapon.com - OBDII Service Modes</link>.','small'),
 P('OBD Solutions - exemplo de Freeze Frame legado: <link href="https://www.scantool.net/static/documentation/ecusim/ecusim-pm.pdf" color="#C55A0A">scantool.net - ECUsim Programming Manual, seção 5.4</link>.','small'),
 P('OBDLink - catálogo de PIDs, incluindo A6: <link href="https://www.obdlink.com/obd-apps/obdlink-app/" color="#C55A0A">obdlink.com - OBDLink App</link>.','small'),
 P('ISO/FDIS 20730-3:2021 - referência pública de F4A6 (ePTI); sua presença na definição não garante suporte em todos os veículos. Conversão e exemplo de F4A6: <link href="https://pelican.clutch.engineering/cars/lincoln/navigator/parameters" color="#C55A0A">Pelican - Lincoln Navigator, Vehicle odometer</link>.','small'),
 P('Nextion - protocolo de upload por microcontrolador: <link href="https://itead.cc/nextion/nextion-hmi-upload-protocol/" color="#C55A0A">itead.cc - Nextion HMI Upload Protocol</link>.','small')
],'REFERÊNCIA')

TOTAL=len(pages)+2
c=canvas.Canvas(str(DEST),pagesize=A4,pageCompression=1);c.setTitle('EPROJECTS DRIVE - Manual completo 1.0.20');c.setAuthor('EPROJECTS DRIVE');c.setSubject('Manual de operação, instalação, diagnóstico e recuperação - 1.0.20');c.setCreator('EPROJECTS DRIVE / ReportLab')
def flag(x,y,scale=1):
 for a in range(3):
  for b in range(2):
   if (a+b)%2==0:c.setFillColor(ORANGE);c.rect(x+a*8*scale,y+b*8*scale,8*scale,8*scale,fill=1,stroke=0)
def footer(n):
 c.setStrokeColor(LINE);c.setLineWidth(.5);c.line(M,45,PW-M,45);c.setFont('Drive',7.5);c.setFillColor(MUTED);c.drawString(M,30,'EPROJECTS DRIVE  |  Manual 1.0.20  |  26/10/2026');c.setFont('DriveBold',9);c.setFillColor(ORANGE);c.drawRightString(PW-M,29,f'{n:02} / {TOTAL:02}')
def normal(n,title,subtitle,section):
 c.setFillColor(colors.white);c.rect(0,0,PW,PH,fill=1,stroke=0);flag(M,PH-45,.8);c.setFont('DriveBold',9);c.setFillColor(INK);c.drawString(M+28,PH-40,'DRIVE');c.setFont('Drive',7.8);c.setFillColor(MUTED);c.drawRightString(PW-M,PH-40,section)
 c.setFillColor(ORANGE);c.rect(M,PH-76,38,3,fill=1,stroke=0);c.setFillColor(INK);c.setFont('DriveBold',25);c.drawString(M,PH-111,title)
 sub=P(subtitle,'small');w,h=sub.wrap(W,50);sub.drawOn(c,M,PH-133-h);footer(n);c.bookmarkPage(f'p{n:02}');c.addOutlineEntry(title,f'p{n:02}',0,False)
def drawflows(flows,n):
 y=PH-180
 for flow in flows:
  w,h=flow.wrap(W,y-62)
  if h>y-62:raise RuntimeError(f'Conteudo excede pagina {n}: {h:.1f} > {y-62:.1f}, {str(flow)[:120]}')
  x=M+(W-w)/2 if isinstance(flow,Image) else M
  flow.drawOn(c,x,y-h);y-=h+getattr(flow,'spaceAfter',0)
 return y

# Cover
c.setFillColor(BLACK);c.rect(0,0,PW,PH,fill=1,stroke=0);flag(M,PH-68,1.4);c.setFillColor(ORANGE);c.setFont('DriveBold',11);c.drawString(M+48,PH-57,'EPROJECTS')
c.setFont('DriveBold',82);c.setFillColor(colors.white);c.drawString(M,PH-197,'DRIVE');c.setFillColor(ORANGE);c.rect(M,PH-220,95,6,fill=1,stroke=0)
c.setFont('Drive',18);c.setFillColor(colors.white);c.drawString(M,PH-264,'MANUAL DO USUÁRIO');c.setFont('Drive',12);c.setFillColor(colors.HexColor('#B6C0C8'));c.drawString(M,PH-292,'Painel, diagnóstico e desempenho em um só lugar')
hero=A/'QUILOMETRAGEM_1_0_20_PREVIA.png';im=PILImage.open(hero);hh=W*im.height/im.width;c.drawImage(str(hero),M,PH-505,width=W,height=hh,mask='auto')
c.setFillColor(ORANGE);c.setFont('DriveBold',11);c.drawString(M,202,'FIRMWARE 1.0.20  /  IHM 1.0.14');c.setFont('Drive',10.5);c.setFillColor(colors.white);c.drawString(M,173,'Guia completo de operação, instalação e recuperação')
c.setFont('Drive',8.5);c.setFillColor(colors.HexColor('#A8B3BD'));c.drawString(M,111,'Edição de 26 de outubro de 2026');c.drawString(M,94,'Prévia de interface com valores ilustrativos. Validação física pendente.')
c.bookmarkPage('p01');c.addOutlineEntry('Capa','p01',0,False);c.showPage()
# Interactive contents
normal(2,'Encontre o que precisa','Toque em um título para abrir a seção correspondente.','GUIA RÁPIDO')
toc=[]
for i,p in enumerate(pages,3):toc.append([P(f'<font color="#F57819">{i:02}</font>','cell'),P(f'<link href="#p{i:02}" color="#202833">{escape(p["title"])}</link>','cell'),P(str(i),'cell')])
tab=Table(toc,colWidths=[28,W-58,30]);tab.setStyle(TableStyle([('VALIGN',(0,0),(-1,-1),'MIDDLE'),('LEFTPADDING',(0,0),(-1,-1),0),('TOPPADDING',(0,0),(-1,-1),3),('BOTTOMPADDING',(0,0),(-1,-1),3),('LINEBELOW',(0,0),(-1,-1),.25,LINE)]))
drawflows([tab],2);c.showPage()
positions=[]
for n,p in enumerate(pages,3):
 normal(n,p['title'],p['subtitle'],p['section']);bottom=drawflows(p['flows'],n);positions.append({'page':n,'title':p['title'],'bottom':round(bottom,2)});c.showPage()
c.save()
(TMP/'manual_layout.json').write_text(json.dumps({'pages':TOTAL,'output':str(DEST),'positions':positions},ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({'pdf':str(DEST),'pages':TOTAL,'bytes':DEST.stat().st_size},ensure_ascii=False,indent=2))
