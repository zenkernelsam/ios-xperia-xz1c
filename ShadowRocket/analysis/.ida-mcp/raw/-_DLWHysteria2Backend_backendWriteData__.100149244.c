// -[DLWHysteria2Backend backendWriteData:] @ 0x100149244 size=0x24c
id __cdecl -[DLWHysteria2Backend backendWriteData:](DLWHysteria2Backend *self, SEL a2, id a3)
{
  id v4; // x19
  NSData *v5; // x20
  unsigned __int64 v6; // x0
  unsigned __int64 v7; // x21
  __int64 v8; // x8
  __int64 v9; // x9
  __int64 v10; // x10
  __int64 v11; // x25
  unsigned __int64 v12; // x23
  unsigned __int64 v13; // x24
  char *v14; // x0
  unsigned __int64 v15; // x22
  __int64 v16; // x0
  NSData *v17; // x21
  NSData *v18; // x19
  __int16 v20; // [xsp+6h] [xbp-7Ah] BYREF
  unsigned int v21; // [xsp+8h] [xbp-78h] BYREF
  unsigned __int8 v22; // [xsp+Eh] [xbp-72h] BYREF
  char v23; // [xsp+Fh] [xbp-71h] BYREF
  __int128 v24; // [xsp+10h] [xbp-70h] BYREF
  __int128 v25; // [xsp+20h] [xbp-60h]
  __int64 v26; // [xsp+30h] [xbp-50h]

  v4 = objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v26 = 0;
    v24 = 0u;
    v25 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWHysteria2Backend addressData](self, "addressData"));
    v6 = -[NSData length](v5, "length");
    v7 = v6;
    v8 = 1;
    v9 = 2;
    v10 = 8;
    if ( !(v6 >> 30) )
      v10 = 4;
    if ( v6 >= 0x4000 )
      v9 = v10;
    if ( v6 >= 0x40 )
      v8 = v9;
    v11 = v8 + v6 + 8;
    v12 = 1152 - (v8 + v6);
    v23 = 0;
    v22 = ((unsigned __int64)objc_msgSend(v4, "length") + -v6 - v8 + 1151) / v12;
    sub_1000C14E4(&v24, (char *)objc_msgSend(v4, "length") + v22 * v11);
    v21 = bswap32(self->super.sessionId);
    v20 = arc4random_uniform(0xFFFFu) + 1;
    if ( objc_msgSend(v4, "length") )
    {
      v13 = 0;
      do
      {
        v14 = (char *)objc_msgSend(v4, "length");
        if ( (unsigned __int64)&v14[-v13] >= v12 )
          v15 = v12;
        else
          v15 = (unsigned __int64)&v14[-v13];
        sub_1000C15A0(&v24, &v21, 4);
        sub_1000C15A0(&v24, &v20, 2);
        sub_1000C15A0(&v24, &v23, 1);
        sub_1000C15A0(&v24, &v22, 1);
        v16 = sub_1001491DC(v26 + v25, v7);
        *(_QWORD *)&v25 = v25 + v16;
        sub_1000C15A0(&v24, -[NSData bytes](objc_retainAutorelease(v5), "bytes"), v7);
        sub_1000C15A0(&v24, (char *)objc_msgSend(objc_retainAutorelease(v4), "bytes") + v13, v15);
        v13 += v15;
        ++v23;
      }
      while ( v13 < (unsigned __int64)objc_msgSend(v4, "length") );
    }
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v26,
              (_QWORD)v25,
              1));
    objc_release(v4);
    v18 = objc_retain(v17);
    objc_release(v5);
  }
  else
  {
    v18 = (NSData *)objc_retain(v4);
  }
  objc_release(v18);
  return objc_autoreleaseReturnValue(v18);
}