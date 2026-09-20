// -[DLWSSHBackend backendWriteData:] @ 0x1001d1160 size=0x2f8
id __cdecl -[DLWSSHBackend backendWriteData:](DLWSSHBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  int v5; // w24
  DLWServer *v6; // x21
  unsigned int v7; // w22
  unsigned int v8; // w0
  unsigned int v9; // w25
  char v10; // w9
  NSData *v11; // x0
  int v12; // w8
  unsigned int v13; // w23
  unsigned __int16 *v14; // x1
  size_t v15; // x2
  NSData *v16; // x20
  NSData *v17; // x20
  NSString *v19; // x23
  __int128 v20; // [xsp+0h] [xbp-80h] BYREF
  __int128 v21; // [xsp+10h] [xbp-70h]
  __int64 v22; // [xsp+20h] [xbp-60h]
  unsigned __int8 v23; // [xsp+37h] [xbp-49h] BYREF
  __int16 v24; // [xsp+38h] [xbp-48h] BYREF
  unsigned __int16 connId; // [xsp+3Ah] [xbp-46h] BYREF
  char v26; // [xsp+3Ch] [xbp-44h] BYREF
  __uint8_t v27; // [xsp+3Dh] [xbp-43h] BYREF
  __int16 v28; // [xsp+3Eh] [xbp-42h] BYREF

  v4 = (NSData *)objc_retain(a3);
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v11 = v4;
LABEL_22:
    v4 = objc_retain(v11);
    v16 = v4;
    goto LABEL_23;
  }
  v28 = 0;
  v5 = self->addr.var0.dst6.__u6_addr8[14];
  v27 = self->addr.var0.dst6.__u6_addr8[14];
  v26 = 0;
  connId = self->connId;
  v24 = __rev16(-[DLWBackend port](self, "port"));
  v23 = 0;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v7 = -[DLWServer udp](v6, "udp");
  objc_release(v6);
  v8 = (unsigned int)-[NSData length](v4, "length");
  if ( v7 == 2 )
  {
    v9 = v8 + 4;
    v26 = 2;
    v10 = 10;
  }
  else
  {
    v9 = v8 + 3;
    v10 = 8;
  }
  if ( v5 == 4 )
  {
    v12 = v9 + 16;
    if ( v7 == 1 )
      v26 = v10;
    goto LABEL_11;
  }
  if ( v5 == 1 )
  {
    v12 = v9 + 4;
LABEL_11:
    v13 = v12 + 2;
    v28 = v12 + 2;
    v22 = 0;
    v20 = 0u;
    v21 = 0u;
    sub_1000C14E4(&v20, (unsigned __int16)(v12 + 2) + 2LL);
    if ( v7 == 2 )
    {
      v28 = bswap32(v13) >> 16;
      sub_1000C15A0(&v20, &v28, 2);
      sub_1000C15A0(&v20, &v26, 1);
      sub_1000C15A0(&v20, &connId, 2);
      sub_1000C15A0(&v20, &v27, 1);
      v5 = v27;
    }
    else
    {
      sub_1000C15A0(&v20, &v28, 2);
      sub_1000C15A0(&v20, &v26, 1);
      sub_1000C15A0(&v20, &connId, 2);
    }
    if ( v5 == 4 )
    {
      v14 = &self->connId + 1;
      v15 = 16;
    }
    else if ( v5 == 1 )
    {
      v14 = &self->connId + 1;
      v15 = 4;
    }
    else
    {
      sub_1000C15A0(&v20, &v23, 1);
      v15 = strlen((const char *)v6);
      v14 = (unsigned __int16 *)v6;
    }
    sub_1000C15A0(&v20, v14, v15);
    sub_1000C15A0(&v20, &v24, 2);
    sub_1000C15A0(&v20, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    v17 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v22,
              (_QWORD)v21,
              1));
    objc_release(v4);
    v11 = v17;
    goto LABEL_22;
  }
  if ( v7 != 1 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
    v6 = -[NSString UTF8String](objc_retainAutorelease(v19), "UTF8String");
    objc_release(v19);
    v23 = strlen((const char *)v6);
    v12 = v9 + v23 + 1;
    goto LABEL_11;
  }
  v16 = 0;
LABEL_23:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v16);
}