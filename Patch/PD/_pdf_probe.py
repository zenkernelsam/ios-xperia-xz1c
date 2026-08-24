import fitz
doc = fitz.open(r"D:\Desktop\Patch\Patch\PD\_ucsi2.pdf")
for i in range(3):
    print("page", i)
    print(doc[i].get_text()[:500])
