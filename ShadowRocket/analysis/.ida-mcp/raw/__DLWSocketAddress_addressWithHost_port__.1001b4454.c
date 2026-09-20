// +[DLWSocketAddress addressWithHost:port:] @ 0x1001b4454 size=0x22c
// local variable allocation has failed, the output may be wrong!
id __cdecl +[DLWSocketAddress addressWithHost:port:](id a1, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  const char *v7; // x0
  const char *v8; // x22
  DLWInterfaceManager *v9; // x22
  unsigned __int8 v10; // w23
  __int64 v11; // x3
  DLWInterfaceManager *v12; // x21
  unsigned int v13; // w22
  NSData *v14; // x20
  NSData *v15; // x0
  DLWInterfaceManager *v16; // x20
  __int64 v18; // [xsp+0h] [xbp-50h] BYREF
  __int64 v19; // [xsp+8h] [xbp-48h] BYREF
  __int64 v20; // [xsp+10h] [xbp-40h]
  unsigned int v21; // [xsp+18h] [xbp-38h]

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  if ( v7 )
  {
    v8 = v7;
    v18 = 0;
    v19 = 0;
    v21 = 0;
    v20 = 0;
    if ( inet_pton(2, v7, (char *)&v18 + 4) == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance", v18));
      v10 = -[DLWInterfaceManager supportsIPv4](v9, "supportsIPv4");
      objc_release(v9);
      if ( (v10 & 1) == 0 )
      {
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "address6WithHost:port:", v6, v4));
LABEL_18:
        v14 = v15;
        goto LABEL_19;
      }
      LOWORD(v18) = 528;
      WORD1(v18) = __rev16(v4);
      goto LABEL_5;
    }
    if ( inet_pton(30, v8, &v19) == 1 )
    {
      if ( v19
        || (_DWORD)v20 != 0xFFFF && (_DWORD)v20 != -65536
        || (v12 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance", v18)),
            v13 = -[DLWInterfaceManager supportsIPv4](v12, "supportsIPv4"),
            objc_release(v12),
            !v13) )
      {
        if ( v19 ^ 0x120 | (unsigned __int16)v20 )
        {
          LOWORD(v18) = 7708;
          WORD1(v18) = __rev16(v4);
          HIDWORD(v18) = 0;
          v16 = objc_retainAutoreleasedReturnValue(
                  +[DLWInterfaceManager sharedInstance](
                    &OBJC_CLASS___DLWInterfaceManager,
                    "sharedInstance",
                    (unsigned int)v18));
          v21 = -[DLWInterfaceManager interfaceIndex](v16, "interfaceIndex");
          objc_release(v16);
          v11 = 28;
        }
        else
        {
          LOWORD(v18) = 528;
          WORD1(v18) = WORD1(v20);
          LODWORD(v20) = 1;
          v19 = 0;
          HIDWORD(v18) = HIDWORD(v20);
          v11 = 20;
        }
        goto LABEL_17;
      }
      LOWORD(v18) = 528;
      WORD1(v18) = __rev16(v4);
      HIDWORD(v18) = HIDWORD(v20);
LABEL_5:
      v11 = 16;
LABEL_17:
      v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v18, v11, v18, v19, v20));
      goto LABEL_18;
    }
  }
  v14 = 0;
LABEL_19:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v14);
}