// -[DLWHTTP2Backend backendHandshake] @ 0x1001da1c4 size=0x2b4
bool __cdecl -[DLWHTTP2Backend backendHandshake](DLWHTTP2Backend *self, SEL a2)
{
  __int64 v3; // x22
  NSString *p_isa; // x20
  const __CFString *v5; // x21
  __CFString *v6; // x0
  NSMutableData *v7; // x21
  NSString *v8; // x0
  NSString *v9; // x22
  DLWServer *v10; // x23
  __int64 v11; // x25
  NSString *v12; // x23
  DLWBackendDelegate *v13; // x19
  __int16 v15; // [xsp+1Ah] [xbp-46h] BYREF
  __int16 v16; // [xsp+1Ch] [xbp-44h] BYREF
  __int16 v17; // [xsp+1Eh] [xbp-42h] BYREF

  if ( -[DLWHTTP2Backend handshaked](self, "handshaked") )
    return 1;
  -[DLWHTTP2Backend setHandshaked:](self, "setHandshaked:", 1);
  v3 = -[DLWBackend port](self, "port");
  p_isa = objc_retainAutoreleasedReturnValue(-[DLWBackend host](self, "host"));
  if ( -[DLWBackend isDatagram](self, "isDatagram") )
  {
    if ( -[DLWUoTBackend isTrustTunnel](self, "isTrustTunnel") )
    {
      v3 = 0;
      v5 = CFSTR("_udp2");
    }
    else
    {
      if ( -[DLWUoTBackend isUoTVersion2](self, "isUoTVersion2") )
        v6 = CFSTR("sp.v2.udp-over-tcp.arpa");
      else
        v6 = CFSTR("sp.udp-over-tcp.arpa");
      v5 = objc_retain(v6);
      v3 = 0;
    }
  }
  else
  {
    if ( !-[NSString containsString:](p_isa, "containsString:", CFSTR(":")) )
      goto LABEL_12;
    v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), p_isa));
  }
  objc_release(p_isa);
  p_isa = &v5->isa;
LABEL_12:
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSMutableData dataWithCapacity:](
           &OBJC_CLASS___NSMutableData,
           "dataWithCapacity:",
           (char *)-[NSString length](p_isa, "length") + 32));
  if ( -[DLWUoTBackend isTrustTunnel](self, "isTrustTunnel") && -[DLWBackend isDatagram](self, "isDatagram") )
    v8 = objc_retain(p_isa);
  else
    v8 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), p_isa, v3));
  v9 = v8;
  v17 = bswap32((unsigned int)-[NSString length](v8, "length")) >> 16;
  -[NSMutableData appendBytes:length:](v7, "appendBytes:length:", &v17, 2);
  -[NSMutableData appendBytes:length:](
    v7,
    "appendBytes:length:",
    -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String"),
    -[NSString length](v9, "length"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v11 = *(_QWORD *)-[DLWServer settings](v10, "settings");
  objc_release(v10);
  if ( v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("Basic %s"), v11));
    v16 = bswap32((unsigned int)-[NSString length](v12, "length")) >> 16;
    -[NSMutableData appendBytes:length:](v7, "appendBytes:length:", &v16, 2);
    -[NSMutableData appendBytes:length:](
      v7,
      "appendBytes:length:",
      -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String"),
      -[NSString length](v12, "length"));
    objc_release(v12);
  }
  else
  {
    v15 = 0;
    -[NSMutableData appendBytes:length:](v7, "appendBytes:length:", &v15, 2);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v13, "writeProxyWithData:startWriting:", v7, 0);
  objc_release(v13);
  objc_release(v9);
  objc_release(v7);
  objc_release(p_isa);
  return 1;
}