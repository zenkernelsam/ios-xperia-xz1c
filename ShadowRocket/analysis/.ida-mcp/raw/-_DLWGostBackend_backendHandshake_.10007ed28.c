// -[DLWGostBackend backendHandshake] @ 0x10007ed28 size=0x320
bool __cdecl -[DLWGostBackend backendHandshake](DLWGostBackend *self, SEL a2)
{
  DLWBackendAddress *v3; // x21
  wa_address_s *v4; // x20
  DLWServer *v5; // x22
  NSString *v6; // x23
  const char *v7; // x21
  DLWServer *v8; // x23
  NSString *v9; // x24
  const char *v10; // x22
  size_t v11; // x23
  size_t v12; // x24
  __int64 v13; // x9
  __int64 v14; // x25
  const char *v15; // x1
  DLWBackendAddress *v16; // x20
  NSData *v17; // x20
  DLWBackendDelegate *v18; // x19
  unsigned __int16 v20; // [xsp+Ch] [xbp-74h] BYREF
  __int16 v21; // [xsp+Eh] [xbp-72h] BYREF
  __int128 v22; // [xsp+10h] [xbp-70h] BYREF
  __int128 v23; // [xsp+20h] [xbp-60h]
  __int64 v24; // [xsp+30h] [xbp-50h]

  if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
    return 1;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v4 = -[DLWBackendAddress address](v3, "address");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v5, "user"));
  v7 = -[NSString UTF8String](objc_retainAutorelease(v6), "UTF8String");
  objc_release(v6);
  objc_release(v5);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v8, "password"));
  v10 = -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
  objc_release(v9);
  objc_release(v8);
  if ( !v7 )
  {
    v11 = 0;
    if ( v10 )
      goto LABEL_4;
LABEL_6:
    v12 = 0;
    goto LABEL_7;
  }
  v11 = strlen(v7);
  if ( !v10 )
    goto LABEL_6;
LABEL_4:
  v12 = strlen(v10);
LABEL_7:
  if ( v11 != 0 && v12 != 0 )
    v13 = v11 + v12 + 5;
  else
    v13 = 0;
  v14 = v4->var6 + v13 + 7;
  v24 = 0;
  v22 = 0u;
  v23 = 0u;
  sub_1000C14E4(&v22, v14);
  sub_1000C15A0(&v22, "\x01", 1);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
    v15 = "\x80";
  else
    v15 = (const char *)&unk_10055F118;
  sub_1000C15A0(&v22, v15, 1);
  v21 = bswap32(v14 - 4) >> 16;
  sub_1000C15A0(&v22, &v21, 2);
  if ( v11 != 0 && v12 != 0 )
  {
    v20 = bswap32(v11 + v12 + 2) >> 16;
    sub_1000C15A0(&v22, "\x01", 1);
    sub_1000C15A0(&v22, &v20, 2);
    v20 = strlen(v7);
    sub_1000C15A0(&v22, &v20, 1);
    sub_1000C15A0(&v22, v7, v20);
    v20 = strlen(v10);
    sub_1000C15A0(&v22, &v20, 1);
    sub_1000C15A0(&v22, v10, v20);
  }
  v20 = bswap32(v4->var6) >> 16;
  sub_1000C15A0(&v22, "\x02", 1);
  sub_1000C15A0(&v22, &v20, 2);
  sub_1000C1C14(&v22, v4);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  -[DLWBackendAddress cleanup](v16, "cleanup");
  objc_release(v16);
  v17 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v24,
            (_QWORD)v23,
            1));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v18, "writeProxyWithData:startWriting:", v17, 1);
  objc_release(v18);
  objc_release(v17);
  return 1;
}