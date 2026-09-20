// -[DLWSocksBackend socksPacketWithData:] @ 0x10018dd14 size=0x188
id __cdecl -[DLWSocksBackend socksPacketWithData:](DLWSocksBackend *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackendAddress *v5; // x21
  wa_address_s *v6; // x22
  __int64 v7; // x21
  char *v8; // x0
  NSMutableData *v9; // x21
  void *v10; // x2
  int var2; // w8
  NSMutableData *v12; // x0
  wa_address_s *v13; // x2
  __int64 var1; // x3
  DLWBackendAddress *v15; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
  v6 = -[DLWBackendAddress address](v5, "address");
  objc_release(v5);
  v7 = v6->var6 + 3LL;
  if ( v4 )
    v8 = (char *)objc_msgSend(v4, "length");
  else
    v8 = 0;
  v9 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", &v8[v7]));
  if ( v4 )
  {
    v10 = &unk_10055F4C4;
  }
  else if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    v10 = &unk_10055FE64;
  }
  else
  {
    v10 = &unk_10055F11C;
  }
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", v10, 3);
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", &v6->var2, 1);
  var2 = v6->var2;
  if ( var2 == 4 )
  {
    v12 = v9;
    v13 = v6;
    var1 = 16;
  }
  else if ( var2 == 1 )
  {
    v12 = v9;
    v13 = v6;
    var1 = 4;
  }
  else
  {
    -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", &v6->var1, 1);
    v13 = (wa_address_s *)v6->var0.var2;
    var1 = v6->var1;
    v12 = v9;
  }
  -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", v13, var1);
  -[NSMutableData appendBytes:length:](v9, "appendBytes:length:", &v6->var5, 2);
  if ( v4 )
    -[NSMutableData appendData:](v9, "appendData:", v4);
  if ( !-[DLWBackend isDatagram](self, "isDatagram") )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    -[DLWBackendAddress cleanup](v15, "cleanup");
    objc_release(v15);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}