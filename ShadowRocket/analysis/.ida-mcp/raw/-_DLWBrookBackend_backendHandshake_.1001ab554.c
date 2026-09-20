// -[DLWBrookBackend backendHandshake] @ 0x1001ab554 size=0x28c
bool __cdecl -[DLWBrookBackend backendHandshake](DLWBrookBackend *self, SEL a2)
{
  bool v3; // w20
  NSString *v4; // x21
  const char *v5; // x20
  int v6; // w21
  unsigned int v7; // w0
  unsigned int v8; // w8
  const char *v9; // x1
  __int64 v10; // x2
  NSData *v11; // x21
  DLWBackendDelegate *v12; // x19
  unsigned __int8 v14; // [xsp+7h] [xbp-69h] BYREF
  unsigned int v15; // [xsp+8h] [xbp-68h] BYREF
  __int16 v16; // [xsp+Eh] [xbp-62h] BYREF
  __int128 v17; // [xsp+10h] [xbp-60h] BYREF
  __int128 v18; // [xsp+20h] [xbp-50h]
  __int64 v19; // [xsp+30h] [xbp-40h]
  _BYTE v20[16]; // [xsp+3Ch] [xbp-34h] BYREF
  _BYTE v21[4]; // [xsp+4Ch] [xbp-24h] BYREF

  if ( (-[DLWBackend flags](self, "flags") & 1) != 0 )
    return 1;
  if ( (-[DLWBackend flags](self, "flags") & 4) == 0 || (-[DLWBackend flags](self, "flags") & 0x10) != 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
    v19 = 0;
    v17 = 0u;
    v18 = 0u;
    v16 = __rev16(-[DLWBackend port](self, "port"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
    objc_release(v4);
    v6 = time(0);
    v7 = -[DLWBackend isDatagram](self, "isDatagram");
    v8 = (v6 & 1) + v6;
    if ( v7 )
      v8 = v6 | 1;
    v15 = bswap32(v8);
    if ( inet_pton(2, v5, v21) )
    {
      sub_1000C14E4(&v17, 57);
      sub_1000C15A0(&v17, &v15, 4);
      sub_1000C15A0(&v17, "\x01", 1);
      v9 = v21;
      v10 = 4;
    }
    else if ( inet_pton(30, v5, v20) )
    {
      sub_1000C14E4(&v17, 69);
      sub_1000C15A0(&v17, &v15, 4);
      sub_1000C15A0(&v17, "\x04", 1);
      v9 = v20;
      v10 = 16;
    }
    else
    {
      v14 = strlen(v5);
      sub_1000C14E4(&v17, v14 + 54LL);
      sub_1000C15A0(&v17, &v15, 4);
      sub_1000C15A0(&v17, "\x03", 1);
      sub_1000C15A0(&v17, &v14, 1);
      v10 = v14;
      v9 = v5;
    }
    sub_1000C15A0(&v17, v9, v10);
    sub_1000C15A0(&v17, &v16, 2);
    sub_100110228(self->encryptor, &v17);
    v3 = 1;
    v11 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v19,
              (_QWORD)v18,
              1));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v12, "writeProxyWithData:startWriting:", v11, 1);
    objc_release(v12);
    objc_release(v11);
  }
  else
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x10);
    -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", 0);
    return 0;
  }
  return v3;
}