// -[DLWAnyTLSBackend backendWriteData:] @ 0x1001a3e9c size=0x180
id __cdecl -[DLWAnyTLSBackend backendWriteData:](DLWAnyTLSBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  DLWBackendAddress *v5; // x20
  wa_address_s *v6; // x21
  NSData *v7; // x0
  NSData *v8; // x20
  NSData *v9; // x19
  __int16 v11; // [xsp+Eh] [xbp-52h] BYREF
  __int128 v12; // [xsp+10h] [xbp-50h] BYREF
  __int128 v13; // [xsp+20h] [xbp-40h]
  __int64 v14; // [xsp+30h] [xbp-30h]

  v4 = (NSData *)objc_retain(a3);
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v14 = 0;
    v12 = 0u;
    v13 = 0u;
    if ( (-[DLWBackend flags](self, "flags") & 4) != 0 )
    {
      sub_1000C14E4(&v12, (char *)-[NSData length](v4, "length") + 2);
    }
    else
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
      v6 = -[DLWBackendAddress address](v5, "address");
      objc_release(v5);
      sub_1000C14E4(&v12, (char *)-[NSData length](v4, "length") + v6->var6 + 3);
      sub_1000C15A0(&v12, "\x01", 1);
      sub_1000C1C14(&v12, v6);
    }
    v11 = bswap32((unsigned int)-[NSData length](v4, "length")) >> 16;
    sub_1000C15A0(&v12, &v11, 2);
    sub_1000C15A0(&v12, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             v14,
             (_QWORD)v13,
             1));
    objc_release(v4);
    v7 = v8;
  }
  else
  {
    v7 = v4;
  }
  v9 = objc_retain(v7);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v9);
}