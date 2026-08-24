sa = open(r"C:\Program Files\Plexim\PLECS 5.0 (64 bit)\PLECS.exe", "rb").read()
print("Standalone (patched) @ file 0x4233C80:", sa[0x4233C80:0x4233C90].hex(" "))
orig = open(r"D:\Desktop\Patch\PLECS\work_blockset_win\PLEBS.exe.orig", "rb").read()
print("Blockset PLEBS.exe    @ file 0x2F87080:", orig[0x2F87080:0x2F87090].hex(" "))
