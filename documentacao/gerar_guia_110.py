from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.lib.colors import HexColor
from reportlab.lib.utils import ImageReader
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
import textwrap
r=Path(__file__).resolve().parent.parent
out=r/'output/pdf/Guia_DRIVE_1_1_0.pdf';out.parent.mkdir(parents=True,exist_ok=True)
pdfmetrics.registerFont(TTFont('UI',r'C:\Windows\Fonts\segoeui.ttf'))
pdfmetrics.registerFont(TTFont('UIB',r'C:\Windows\Fonts\segoeuib.ttf'))
c=canvas.Canvas(str(out),pagesize=(595,842));c.setTitle('DRIVE 1.1.0 - Guia de instalação e aparência');c.setAuthor('EPROJECTS')
def page(n,title,sub):
 c.setFillColor(HexColor('#080c10'));c.rect(0,0,595,842,fill=1,stroke=0)
 c.setFillColor(HexColor('#ff7900'));c.setFont('UIB',12);c.drawString(38,800,'EPROJECTS / DRIVE 1.1.0')
 c.setFillColor(HexColor('#ffffff'));c.setFont('UIB',25);c.drawString(38,755,title)
 c.setFillColor(HexColor('#a6b0ba'));c.setFont('UI',10);c.drawString(38,730,sub)
 c.setStrokeColor(HexColor('#3a464f'));c.line(38,52,557,52)
 c.setFont('UI',9);c.drawString(38,34,'Guia da versão 1.1.0 - prévias com valores ilustrativos');c.drawRightString(557,34,str(n))
def para(y,title,body):
 c.setFillColor(HexColor('#ff7900'));c.setFont('UIB',13);c.drawString(38,y,title)
 c.setFillColor(HexColor('#e6ebf0'));c.setFont('UI',11)
 words=body.split();lines=[];line=''
 for w in words:
  candidate=(line+' '+w).strip()
  if pdfmetrics.stringWidth(candidate,'UI',11)>515:lines.append(line);line=w
  else:line=candidate
 if line:lines.append(line)
 for i,line in enumerate(lines):c.drawString(38,y-22-i*17,line)
 return y-38-len(lines)*17
def pic(theme,name,x,y,w=250):
 c.drawImage(str(r/f'assets/tema{theme}/previa_1_1_0_{name}.png'),x,y,width=w,height=w*2/3)
page(1,'Novo visual. Mesmo DRIVE.','Interface escura, navegação direta e cores por perfil.')
pic(0,'menu',38,355,519)
para(315,'Uma atualização de interface completa','O painel adapta o espaço a um até seis cartões por página. Até 12 indicadores continuam disponíveis em duas páginas. Os recursos de leitura, diagnóstico, viagens, manutenção e Racing foram preservados.')
para(190,'Atualize as duas partes','Esta versão precisa do firmware 1.1.0 e da IHM 1.1.0. O tema e os recursos gráficos dependem dos dois arquivos. A nova versão ainda requer validação física no aparelho e no veículo.')
c.showPage()
page(2,'Instalar a versão 1.1.0','Extraia o pacote inteiro e confira a porta COM atual.')
y=680
for title,body in [
('1 / Firmware','Feche o Monitor Serial e outras janelas de Upload. Execute GRAVAR_UNIDADE.cmd e informe a COM. Alternativa: abra o .ino no Arduino IDE, mantendo todos os arquivos da pasta. Use ESP32 Dev Module clássico, core 3.3.2 e Huge APP (3MB No OTA).'),
('2 / Autorizar a ponte','Abra Ajustes > Atualizar na tela e informe sua senha. Se a tela estiver indisponível, execute LIBERAR_ENVIO.cmd, escolha a COM e informe a senha. A proteção continua ativa.'),
('3 / Atualizar a IHM','Abra EPROJECTS_DRIVE_1_1_0.HMI no Nextion Editor. Compile e faça Upload pela mesma COM, a 115200. Não abra o Monitor Serial durante o envio. Mantenha a alimentação até concluir.'),
('4 / Confirmar','Confirme a atualização concluída na tela. Verifique a versão na Central do Sistema. Teste primeiro o Modo Teste e depois a conexão real com o veículo.'),
('Preservar seus dados','Não apague toda a flash. Os formatos de perfis, configurações e históricos foram preservados. O utilitário de gravação usa o Arduino CLI configurado neste computador; em outro computador, utilize o Arduino IDE.')]: y=para(y,title,body)-17
c.showPage()
page(3,'A sua cor, em todo o tema','Ajustes > Aparência > Cor de destaque > Salvar.')
for i,(x,y) in enumerate([(38,505),(310,505),(38,285),(310,285)]):
 pic(i,'painel2',x,y,247)
 c.setFillColor(HexColor('#e6ebf0'));c.setFont('UIB',11);c.drawString(x,y-20,['LARANJA','AZUL','VERDE','BRANCO'][i])
para(205,'O que muda','Os números, botões e ícones decorativos seguem a cor escolhida para o perfil. Prévia mostra o resultado; Cancelar descarta a alteração. Brilho diurno/noturno e modo simplificado continuam disponíveis.')
para(110,'Cores com significado','Avisos, estado da conexão e luzes de troca de marcha preservam as cores de estado, independentemente do tema.')
c.showPage()
page(4,'Atalhos e conferência','Os gestos e ações existentes continuam disponíveis.')
pic(0,'racing',38,370,519)
para(335,'Painel e Racing','Toque no cartão para mínimo, máximo e média; segure por 2 segundos para substituir o indicador. No Racing, Histórico abre os tempos; Rearmar prepara a próxima tentativa; Zerar limpa o mostrador. A exclusão de tempos exige confirmação no histórico.')
para(230,'O que foi verificado','20 regressões em C, leitores e telas de diagnóstico, Freeze Frame e KM, perfis e estatísticas. Os quatro temas passaram por 432 quadros de painel e 56 quadros de cronômetro, incluindo o zero inicial e a vírgula.')
para(120,'Limite da validação','Testes no computador não substituem o teste físico. O suporte a cada sensor continua dependendo do veículo e do adaptador OBD.')
c.showPage();c.save();print(out)
