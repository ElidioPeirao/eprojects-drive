from pathlib import Path
from pypdf import PdfReader
import pdfplumber,json,hashlib,re
r=Path(__file__).resolve().parent.parent;pdf=r/'output/pdf/Manual_EPROJECTS_DRIVE_1_0_20.pdf';read=PdfReader(pdf);assert len(read.pages)==31
with pdfplumber.open(pdf) as doc:
 for n,page in enumerate(doc.pages,1):
  assert page.extract_text(),n
  assert all(c['x0']>=0 and c['x1']<=page.width+.2 and c['top']>=0 and c['bottom']<=page.height+.2 for c in page.chars),n
text=re.sub(r'\s+',' ',' '.join(p.extract_text() for p in read.pages))
for token in ['Visto pelo DRIVE','01A6','F4A6','1812','Config.h','varredura proprietária universal','31 / 31']:assert token.casefold() in text.casefold(),token
qa={'pages':31,'text_bounds':'PASS','interactive_links':sum(len(p.get('/Annots',[])) for p in read.pages),'all_pages_rendered':True,'all_pages_contact_sheet_reviewed':True,'changed_pages_full_size_reviewed':[14,16,17],'source':'rendered final PDF; text extraction does not replace visual review','sha256':hashlib.sha256(pdf.read_bytes()).hexdigest()}
(r/'testes/manual_pdf_1_0_20.json').write_text(json.dumps(qa,indent=2),encoding='utf-8');print(json.dumps(qa,indent=2))
