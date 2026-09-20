// -[MMDB lookupAsn:] @ 0x1002443e0
unsigned int __cdecl -[MMDB lookupAsn:](MMDB *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x21
  const char *v7; // x20
  void *v8; // x22
  __int16 v9; // w8
  unsigned int v11; // [xsp+Ch] [xbp-44h] BYREF
  __int64 v12; // [xsp+10h] [xbp-40h] BYREF
  __int64 v13; // [xsp+18h] [xbp-38h] BYREF
  __int64 v14; // [xsp+20h] [xbp-30h]
  int v15; // [xsp+28h] [xbp-28h]

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = (const char *)objc_msgSend(v6, "UTF8String");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  if ( v8 )
  {
    v12 = 0;
    v13 = 0;
    v15 = 0;
    v14 = 0;
    v11 = 0;
    if ( inet_pton(2, v7, (char *)&v12 + 4) == 1 )
    {
      v9 = 528;
      goto LABEL_4;
    }
    if ( inet_pton(30, v7, &v13) == 1 )
    {
      if ( !(_DWORD)v13 && !HIDWORD(v13) && (_DWORD)v14 == -65536 )
      {
        LOWORD(v12) = 528;
        HIDWORD(v12) = HIDWORD(v14);
        goto LABEL_5;
      }
      v9 = 7708;
LABEL_4:
      LOWORD(v12) = v9;
LABEL_5:
      -[MMDB lookupWithSocketAddress:asn:aso:](self, "lookupWithSocketAddress:asn:aso:", &v12, &v11, 0);
      return v11;
    }
  }
  return 0;
}
