// -[MMDB lookup:] @ 0x10024422c
id __cdecl -[MMDB lookup:](MMDB *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x21
  const char *v7; // x20
  void *v8; // x22
  __int16 v9; // w8
  __CFString *v10; // x0
  __int64 v12; // [xsp+0h] [xbp-40h] BYREF
  __int64 v13; // [xsp+8h] [xbp-38h] BYREF
  __int64 v14; // [xsp+10h] [xbp-30h]
  int v15; // [xsp+18h] [xbp-28h]

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = (const char *)objc_msgSend(v6, "UTF8String");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  if ( !v8 )
    goto LABEL_11;
  v12 = 0;
  v13 = 0;
  v15 = 0;
  v14 = 0;
  if ( inet_pton(2, v7, (char *)&v12 + 4) == 1 )
  {
    v9 = 528;
    goto LABEL_4;
  }
  if ( inet_pton(30, v7, &v13) != 1 )
  {
LABEL_11:
    v10 = CFSTR("--");
    return objc_autoreleaseReturnValue(v10);
  }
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
  v10 = (__CFString *)objc_retainAutoreleasedReturnValue(-[MMDB lookupWithSocketAddress:](self, "lookupWithSocketAddress:", &v12));
  return objc_autoreleaseReturnValue(v10);
}
