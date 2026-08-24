import fitz
doc = fitz.open(r"D:\Desktop\Patch\Patch\PD\_ucsi2.pdf")
with open(r"D:\Desktop\Patch\Patch\PD\_ucsi_text.txt", "w", encoding="utf-8") as f:
    for i, page in enumerate(doc):
        f.write(f"\n===== PAGE {i} =====\n")
        f.write(page.get_text())
print("done")
