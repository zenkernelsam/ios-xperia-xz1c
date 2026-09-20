// -[DLWDoqSocket generateFakeAddress] @ 0x1001cfdd4 size=0xe0
void __cdecl -[DLWDoqSocket generateFakeAddress](DLWDoqSocket *self, SEL a2)
{
  NSData *v3; // x20
  NSData *v4; // x20
  _WORD v5[2]; // [xsp+8h] [xbp-28h] BYREF
  int v6; // [xsp+Ch] [xbp-24h]
  __int64 v7; // [xsp+10h] [xbp-20h]

  v7 = 0;
  v5[1] = bswap32(arc4random_uniform(0xE0BFu) + 8000) >> 16;
  v5[0] = 528;
  v6 = *(_DWORD *)(sub_100045F34() + 8);
  v3 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v5, 16));
  -[DLWDoqSocket setLocalAddress:](self, "setLocalAddress:", v3);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket localAddress](self, "localAddress"));
  -[DLWDoqSocket setRemoteAddress:](self, "setRemoteAddress:", v4);
  objc_release(v4);
}