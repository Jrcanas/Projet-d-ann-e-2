from pathlib import Path
from pypdf import PdfReader

p = Path(r"E:\Anas\ULB\BA2-info\Projet d'année\group-6\projet_info Slides.pdf")
print('exists', p.exists())
reader = PdfReader(str(p))
print('pages', len(reader.pages))
for i, page in enumerate(reader.pages[:8], 1):
    txt = page.extract_text() or ''
    print(f'---PAGE {i}---')
    print(txt[:4000])
