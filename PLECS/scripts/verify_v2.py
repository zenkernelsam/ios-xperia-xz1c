import hashlib
d = open(r"D:\Desktop\Patch\PLECS\scripts\plecs.mexw64.v2", "rb").read()
print("site1 @0x3F97E80:", d[0x3F97E80:0x3F97E83].hex(" "))
print("site2 @0x100F80 :", d[0x100F80:0x100F89].hex(" "))
print("sha256:", hashlib.sha256(d).hexdigest())
