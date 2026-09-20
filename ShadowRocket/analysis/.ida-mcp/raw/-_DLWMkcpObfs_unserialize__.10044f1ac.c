// -[DLWMkcpObfs unserialize:] @ 0x10044f1ac
void __cdecl -[DLWMkcpObfs unserialize:](DLWMkcpObfs *self, SEL a2, id a3)
{
  id v4; // x20

  v4 = objc_retain(a3);
  objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, -[DLWMkcpObfs size](self, "size"), 0, 0);
  objc_release(v4);
}
