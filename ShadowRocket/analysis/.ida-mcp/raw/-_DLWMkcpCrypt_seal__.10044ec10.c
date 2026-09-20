// -[DLWMkcpCrypt seal:] @ 0x10044ec10
void __cdecl -[DLWMkcpCrypt seal:](DLWMkcpCrypt *self, SEL a2, id a3)
{
  id v4; // x19
  evp_cipher_ctx_st *enc; // x22
  void *v6; // x0
  void *v7; // x21
  char *v8; // x22
  unsigned int v9; // w21
  unsigned int v10; // w20
  void *v11; // x20
  _BYTE *v12; // x21
  __int64 v13; // x23
  void *v14; // x0
  unsigned __int64 v15; // x8
  int v16; // [xsp+Ch] [xbp-34h] BYREF

  v4 = objc_retain(a3);
  enc = self->enc;
  v6 = objc_msgSend(v4, "length");
  v7 = v6;
  if ( enc )
  {
    v16 = 0;
    objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 0, 0, 12);
    objc_msgSend(v4, "increaseLengthBy:", 16);
    v8 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
    sub_1002E7330(v8, 12);
    sub_1002666DC(self->enc, 0, 0, 0, v8);
    sub_10026676C(self->enc, v8 + 12, &v16, v8 + 12, v7);
    sub_100266C4C(self->enc, &v8[v16 + 12], &v16);
    sub_10026651C(self->enc, 16, 16, &v8[(int)v7 + 12]);
  }
  else
  {
    v9 = bswap32((unsigned int)v6) >> 16;
    objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 0, 0, 6);
    *((_WORD *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes") + 2) = v9;
    v10 = bswap32(
            -[DLWMkcpCrypt fnv1a32:length:](
              self,
              "fnv1a32:length:",
              (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes") + 4,
              (char *)objc_msgSend(v4, "length") - 4));
    *(_DWORD *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes") = v10;
    v11 = objc_msgSend(v4, "length");
    if ( ((unsigned __int8)v11 & 3) != 0 )
      objc_msgSend(v4, "increaseLengthBy:", 4LL - ((unsigned __int8)v11 & 3));
    v12 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
    if ( (unsigned __int64)objc_msgSend(v4, "length") >= 5 )
    {
      v13 = 0;
      do
      {
        v12[v13 + 4] ^= v12[v13];
        v14 = objc_msgSend(v4, "length");
        v15 = v13 + 5;
        ++v13;
      }
      while ( v15 < (unsigned __int64)v14 );
    }
    if ( ((unsigned __int8)v11 & 3) != 0 )
      objc_msgSend(v4, "setLength:", v11);
  }
  objc_release(v4);
}
