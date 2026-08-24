import fitz
doc = fitz.open(r"D:\Desktop\Patch\Patch\PD\_ucsi2.pdf")
count=0
for i, page in enumerate(doc):
    text = page.get_text()
    if "RDO" in text:
        count += 1
        print("--- page", i, "---")
        lines = text.splitlines()
        for j, l in enumerate(lines):
            if "RDO" in l:
                start=max(0,j-3); end=min(len(lines),j+8)
                print("\n".join(lines[start:end]))
                print("====")
        if count >= 30:
            break
print("total pages with RDO", count)
