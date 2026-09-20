// -[DLWGostSession websocketFrameWithBytes:] @ 0x10014ebe4 size=0xe0
void __cdecl -[DLWGostSession websocketFrameWithBytes:](DLWGostSession *self, SEL a2, wa_buf_s *a3)
{
  unsigned __int64 var2; // x8
  unsigned int v5; // w9
  __int16 v6; // w21
  bool v7; // w23
  char v8; // w24
  __int64 v9; // x20
  char *var4; // x22
  unsigned __int64 v11; // x9
  __int64 i; // x10
  uint32_t v13; // [xsp+Ch] [xbp-34h] BYREF

  var2 = a3->var2;
  v5 = bswap32(var2) >> 16;
  if ( var2 <= 0x7D )
    v6 = 0;
  else
    v6 = v5;
  v7 = var2 <= 0x7D || (unsigned __int16)a3->var2 == 0;
  if ( var2 <= 0x7D )
    v8 = var2 | 0x80;
  else
    v8 = -2;
  if ( var2 <= 0x7D )
    v9 = 6;
  else
    v9 = 8;
  sub_1000C1908(a3, 0, v9);
  var4 = a3->var4;
  *var4 = -126;
  var4[1] = v8;
  if ( !v7 )
    *((_WORD *)var4 + 1) = v6;
  v13 = arc4random_uniform(0xFFFFu);
  *(_DWORD *)&var4[v9 - 4] = v13;
  v11 = a3->var2 - v9;
  if ( v11 )
  {
    for ( i = 0; i != v11; ++i )
      var4[v9 + i] ^= *(_BYTE *)((unsigned __int64)&v13 | i & 3);
  }
}