// -[DLWHysteriaBackend backendWriteData:] @ 0x10014840c size=0x254
id __cdecl -[DLWHysteriaBackend backendWriteData:](DLWHysteriaBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  NSString *v5; // x21
  const char *v6; // x20
  unsigned int v7; // w21
  __int64 v8; // x25
  char *v9; // x24
  unsigned __int64 v10; // x25
  char *v11; // x0
  char *v12; // x22
  NSData *v13; // x20
  NSData *v14; // x0
  NSData *v15; // x19
  __int16 v17; // [xsp+0h] [xbp-80h] BYREF
  __int16 v18; // [xsp+2h] [xbp-7Eh] BYREF
  __int16 v19; // [xsp+4h] [xbp-7Ch] BYREF
  __int16 v20; // [xsp+6h] [xbp-7Ah] BYREF
  unsigned int v21; // [xsp+8h] [xbp-78h] BYREF
  unsigned __int8 v22; // [xsp+Eh] [xbp-72h] BYREF
  char v23; // [xsp+Fh] [xbp-71h] BYREF
  __int128 v24; // [xsp+10h] [xbp-70h] BYREF
  __int128 v25; // [xsp+20h] [xbp-60h]
  __int64 v26; // [xsp+30h] [xbp-50h]

  v4 = (NSData *)objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v26 = 0;
    v24 = 0u;
    v25 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    v6 = -[NSString UTF8String](objc_retainAutorelease(v5), "UTF8String");
    objc_release(v5);
    v7 = strlen(v6);
    v8 = (unsigned int)(unsigned __int16)v7 + 14;
    v9 = (char *)(1160 - v8);
    v23 = 0;
    v22 = (-[NSData length](v4, "length") - v8 + 1159) / (1160 - v8);
    sub_1000C14E4(&v24, (char *)-[NSData length](v4, "length") + v22 * (unsigned __int64)(unsigned int)v8);
    v21 = bswap32(self->sessionId);
    v20 = bswap32(v7) >> 16;
    v19 = __rev16(-[DLWBackend port](self, "port"));
    v18 = arc4random_uniform(0xFFFFu) + 1;
    if ( -[NSData length](v4, "length") )
    {
      v10 = 0;
      do
      {
        v11 = -[NSData length](v4, "length");
        if ( &v11[-v10] >= v9 )
          v12 = v9;
        else
          v12 = &v11[-v10];
        sub_1000C15A0(&v24, &v21, 4);
        sub_1000C15A0(&v24, &v20, 2);
        if ( (_WORD)v7 )
          sub_1000C15A0(&v24, v6, (unsigned __int16)v7);
        sub_1000C15A0(&v24, &v19, 2);
        sub_1000C15A0(&v24, &v18, 2);
        sub_1000C15A0(&v24, &v23, 1);
        sub_1000C15A0(&v24, &v22, 1);
        v17 = bswap32((unsigned int)v12) >> 16;
        sub_1000C15A0(&v24, &v17, 2);
        sub_1000C15A0(&v24, (char *)-[NSData bytes](objc_retainAutorelease(v4), "bytes") + v10, v12);
        v10 += (unsigned __int64)v12;
        ++v23;
      }
      while ( v10 < -[NSData length](v4, "length") );
    }
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v26,
              (_QWORD)v25,
              1));
    objc_release(v4);
    v14 = v13;
  }
  else
  {
    v14 = v4;
  }
  v15 = objc_retain(v14);
  objc_release(v15);
  return objc_autoreleaseReturnValue(v15);
}