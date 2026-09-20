// -[MMDB lookupAso:] @ 0x1002444e8
id __cdecl -[MMDB lookupAso:](MMDB *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x20
  const char *v7; // x21
  void *v8; // x22
  __CFString *v9; // x20
  const __CFString **v10; // x20
  __CFString *v11; // x0
  int v12; // w8
  const __CFString *v14; // [xsp+8h] [xbp-58h] BYREF
  const __CFString *v15; // [xsp+10h] [xbp-50h] BYREF
  const __CFString *v16; // [xsp+18h] [xbp-48h] BYREF
  __int64 v17; // [xsp+20h] [xbp-40h] BYREF
  __int64 v18; // [xsp+28h] [xbp-38h] BYREF
  __int64 v19; // [xsp+30h] [xbp-30h]
  int v20; // [xsp+38h] [xbp-28h]

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = (const char *)objc_msgSend(v6, "UTF8String");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  v9 = &stru_100735290;
  if ( v8 )
  {
    v17 = 0;
    v18 = 0;
    v20 = 0;
    v19 = 0;
    if ( inet_pton(2, v7, (char *)&v17 + 4) == 1 )
    {
      LOWORD(v17) = 528;
      v16 = &stru_100735290;
      v10 = &v16;
    }
    else
    {
      v12 = inet_pton(30, v7, &v18);
      v11 = &stru_100735290;
      if ( v12 != 1 )
      {
        v9 = 0;
        goto LABEL_11;
      }
      if ( (_DWORD)v18 || HIDWORD(v18) || (_DWORD)v19 != -65536 )
      {
        LOWORD(v17) = 7708;
        v14 = &stru_100735290;
        v10 = &v14;
      }
      else
      {
        LOWORD(v17) = 528;
        HIDWORD(v17) = HIDWORD(v19);
        v15 = &stru_100735290;
        v10 = &v15;
      }
    }
    -[MMDB lookupWithSocketAddress:asn:aso:](self, "lookupWithSocketAddress:asn:aso:", &v17, 0, v10);
    v11 = objc_retain((id)objc_retain((id)*v10));
    v9 = v11;
LABEL_11:
    objc_release(v11);
  }
  return objc_autoreleaseReturnValue(v9);
}
