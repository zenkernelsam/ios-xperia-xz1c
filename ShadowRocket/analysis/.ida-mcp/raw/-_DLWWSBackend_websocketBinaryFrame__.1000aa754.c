// -[DLWWSBackend websocketBinaryFrame:] @ 0x1000aa754 size=0x130
void __cdecl -[DLWWSBackend websocketBinaryFrame:](DLWWSBackend *self, SEL a2, wa_buf_s *a3)
{
  unsigned __int64 var2; // x8
  __int16 v5; // w22
  unsigned __int64 v6; // x21
  char v7; // w25
  bool v8; // w23
  __int64 v9; // x24
  bool v10; // w26
  unsigned __int64 v11; // x9
  unsigned __int64 v12; // x10
  unsigned int v13; // w8
  __int64 v14; // x20
  char *var4; // x8
  char *v16; // x21
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x10
  __int64 v19; // x8
  char *v20; // x9

  var2 = a3->var2;
  if ( var2 > 0x7D )
  {
    v11 = var2 >> 16;
    v12 = bswap64(var2);
    v13 = bswap32(var2) >> 16;
    if ( v11 )
      v5 = 0;
    else
      v5 = v13;
    if ( v11 )
      v6 = v12;
    else
      v6 = 0;
    v8 = v11 == 0;
    v10 = v11 != 0;
    if ( v11 )
      v9 = 10;
    else
      v9 = 4;
    if ( v11 )
      v7 = -1;
    else
      v7 = -2;
  }
  else
  {
    v5 = 0;
    v6 = 0;
    v7 = var2 | 0x80;
    v8 = 1;
    v9 = 2;
    v10 = 1;
  }
  v14 = v9 + 4;
  sub_1000C19F8(a3, 0, v9 + 4, 0);
  var4 = a3->var4;
  *var4 = -126;
  var4[1] = v7;
  if ( v10 )
  {
    if ( !v8 )
      *(_QWORD *)(var4 + 2) = v6;
  }
  else
  {
    *((_WORD *)var4 + 1) = v5;
  }
  v16 = &var4[v9];
  arc4random_buf(&var4[v9], 4u);
  v17 = a3->var2;
  v18 = v17 - v14;
  if ( v17 != v14 )
  {
    v19 = 0;
    v20 = &a3->var4[v14];
    if ( v18 <= 1 )
      v18 = 1;
    do
    {
      v20[v19] ^= v16[v19 & 3];
      ++v19;
    }
    while ( v18 != v19 );
  }
}