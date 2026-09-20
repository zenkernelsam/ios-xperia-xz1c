// -[DLWMkcpObfsSRTP serialize:] @ 0x10044f87c
void __cdecl -[DLWMkcpObfsSRTP serialize:](DLWMkcpObfsSRTP *self, SEL a2, id a3)
{
  id v4; // x20
  _BYTE v5[4]; // [xsp+Ch] [xbp-14h] BYREF

  v4 = objc_retain(a3);
  -[DLWMkcpObfsSRTP serializeBytes:](self, "serializeBytes:", v5);
  objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 0, v5, 4);
  objc_release(v4);
}
