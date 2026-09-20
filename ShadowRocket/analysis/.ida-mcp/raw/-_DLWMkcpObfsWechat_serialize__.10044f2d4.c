// -[DLWMkcpObfsWechat serialize:] @ 0x10044f2d4
void __cdecl -[DLWMkcpObfsWechat serialize:](DLWMkcpObfsWechat *self, SEL a2, id a3)
{
  id v4; // x20
  _BYTE v5[13]; // [xsp+Bh] [xbp-25h] BYREF

  v4 = objc_retain(a3);
  -[DLWMkcpObfsWechat serializeBytes:](self, "serializeBytes:", v5);
  objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 0, v5, 13);
  objc_release(v4);
}
