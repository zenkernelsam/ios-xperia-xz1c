// -[DLWChainSocket writeChainConnectData] @ 0x100085a48 size=0x26c
void __cdecl -[DLWChainSocket writeChainConnectData](DLWChainSocket *self, SEL a2)
{
  NSData *v3; // x20
  NSData *v4; // x0
  DLWSocketAddress *v5; // x20
  NSString *v6; // x21
  _WORD *v7; // x21
  NSMutableData *v8; // x20
  char *v9; // x2
  NSMutableData *v10; // x0
  __int64 v11; // x3
  NSString *v12; // x20
  unsigned __int8 v13; // w21
  NSString *v14; // x21
  const char *v15; // x22
  NSString *v16; // x23
  __int16 *v17; // x2
  DLWTcpSocket *v18; // x19
  unsigned __int8 v19; // [xsp+Dh] [xbp-33h] BYREF
  __int16 v20; // [xsp+Eh] [xbp-32h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteAddress](self, "lastRemoteAddress"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteAddress](self, "lastRemoteAddress"));
    v5 = (DLWSocketAddress *)v4;
LABEL_5:
    v7 = -[NSData bytes](objc_retainAutorelease(v4), "bytes");
    goto LABEL_6;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteHost](self, "lastRemoteHost"));
  v5 = objc_retainAutoreleasedReturnValue(
         +[DLWSocketAddress addressWithHost:port:](
           &OBJC_CLASS___DLWSocketAddress,
           "addressWithHost:port:",
           v6,
           -[DLWChainSocket lastRemotePort](self, "lastRemotePort")));
  objc_release(v6);
  if ( v5 )
  {
    v4 = (NSData *)v5;
    goto LABEL_5;
  }
  v7 = 0;
LABEL_6:
  objc_release(v5);
  if ( v7 )
  {
    if ( *((_BYTE *)v7 + 1) == 30 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 22));
      -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &unk_10055F125, 4);
      v9 = (char *)(v7 + 4);
      v10 = v8;
      v11 = 16;
    }
    else
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 10));
      -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &unk_10055F12A, 4);
      v9 = (char *)(v7 + 2);
      v10 = v8;
      v11 = 4;
    }
    -[NSMutableData appendBytes:length:](v10, "appendBytes:length:", v9, v11);
    v17 = v7 + 1;
  }
  else
  {
    v20 = __rev16(-[DLWChainSocket lastRemotePort](self, "lastRemotePort"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteHost](self, "lastRemoteHost"));
    v13 = (unsigned __int8)-[NSString length](v12, "length");
    objc_release(v12);
    v19 = v13;
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v13 + 7LL));
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &unk_10055F120, 4);
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v19, 1);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteHost](self, "lastRemoteHost"));
    v15 = -[NSString UTF8String](objc_retainAutorelease(v14), "UTF8String");
    v16 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteHost](self, "lastRemoteHost"));
    -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", v15, -[NSString length](v16, "length"));
    objc_release(v16);
    objc_release(v14);
    v17 = &v20;
  }
  -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", v17, 2);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket writeData:withTimeout:tag:](v18, "writeData:withTimeout:tag:", v8, -3, -1.0);
  objc_release(v18);
  objc_release(v8);
}