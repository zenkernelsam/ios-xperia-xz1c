// -[DLWMkcpCrypt open:] @ 0x10044edfc
bool __cdecl -[DLWMkcpCrypt open:](DLWMkcpCrypt *self, SEL a2, id a3)
{
  id v4; // x19
  evp_cipher_ctx_st *dec; // x22
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x21
  char *v8; // x21
  void *v9; // x22
  unsigned int v10; // w24
  char *v11; // x23
  __int64 v12; // x3
  __int64 v13; // x21
  __int64 v14; // x20
  bool v15; // w20
  unsigned __int64 v16; // x23
  void *v17; // x22
  char *v18; // x8
  char *v19; // x9
  unsigned int v20; // w8
  int v21; // w8
  unsigned int v23; // [xsp+4h] [xbp-3Ch]
  unsigned __int16 v24; // [xsp+Ah] [xbp-36h] BYREF
  int v25; // [xsp+Ch] [xbp-34h] BYREF

  v4 = objc_retain(a3);
  dec = self->dec;
  v6 = (unsigned __int64)objc_msgSend(v4, "length");
  v7 = v6;
  if ( dec )
  {
    if ( v6 >= 0x1D )
    {
      v8 = (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
      v9 = objc_msgSend(v4, "length");
      v10 = (unsigned int)objc_msgSend(v4, "length");
      v25 = 0;
      if ( (unsigned int)sub_100266724(self->dec, 0, 0, 0, v8) )
      {
        v11 = v8 + 12;
        if ( (unsigned int)sub_100266E70(self->dec, v8 + 12, &v25, v8 + 12, v10 - 28) )
        {
          v12 = (__int64)v9 + (_QWORD)v8 - 16;
          v13 = v25;
          if ( (unsigned int)sub_10026651C(self->dec, 17, 16, v12) )
          {
            if ( (unsigned int)sub_10026714C(self->dec, &v11[v25], &v25) )
            {
              v14 = v25;
              objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 12, 0, 0);
              objc_msgSend(v4, "setLength:", v14 + v13);
              v15 = 1;
              goto LABEL_19;
            }
          }
        }
      }
    }
LABEL_18:
    v15 = 0;
    goto LABEL_19;
  }
  v16 = v6 & 3;
  if ( (v6 & 3) != 0 )
    objc_msgSend(v4, "increaseLengthBy:", 4 - v16);
  v17 = objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v18 = (char *)objc_msgSend(v4, "length") - 1;
  if ( (unsigned __int64)v18 >= 4 )
  {
    v19 = &v18[(_QWORD)v17];
    do
    {
      *v19 ^= *(v19 - 4);
      --v19;
      --v18;
    }
    while ( (unsigned __int64)v18 > 3 );
  }
  if ( v16 )
    objc_msgSend(v4, "setLength:", v7);
  objc_msgSend(v4, "getBytes:range:", &v24, 4, 2);
  v20 = bswap32(v24);
  v24 = HIWORD(v20);
  if ( (char *)objc_msgSend(v4, "length") - 6 != (_BYTE *)HIWORD(v20) )
    goto LABEL_18;
  v23 = bswap32(
          -[DLWMkcpCrypt fnv1a32:length:](
            self,
            "fnv1a32:length:",
            (char *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes") + 4,
            (char *)objc_msgSend(v4, "length") - 4));
  v21 = *(_DWORD *)objc_msgSend(objc_retainAutorelease(v4), "mutableBytes");
  v15 = v21 == v23;
  if ( v21 == v23 )
    objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 6, 0, 0);
LABEL_19:
  objc_release(v4);
  return v15;
}
