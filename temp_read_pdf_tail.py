from pathlib import Path
from pypdf import PdfReader

p = Path(r"E:\Anas\ULB\BA2-info\Projet d'année\group-6\projet_info Slides.pdf")
reader = PdfReader(str(p))
for i, page in enumerate(reader.pages[8:], 9):
    txt = page.extract_text() or ''
    print(f'---PAGE {i}---')
    print(txt[:4000])
