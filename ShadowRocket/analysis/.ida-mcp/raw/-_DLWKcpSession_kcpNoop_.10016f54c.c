// -[DLWKcpSession kcpNoop] @ 0x10016f54c size=0x10c
void __cdecl -[DLWKcpSession kcpNoop](DLWKcpSession *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  DLWSnappyStreamWriter *v5; // x20
  _BYTE v6[2]; // [xsp+8h] [xbp-28h] BYREF
  __int16 v7; // [xsp+Ah] [xbp-26h]
  int v8; // [xsp+Ch] [xbp-24h]

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("kcp session <%@> send noop frame"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWKcpSession setNoops:](self, "setNoops:", -[DLWKcpSession noops](self, "noops") + 1);
  v6[0] = -[DLWKcpSession kcpVersion](self, "kcpVersion");
  v6[1] = 3;
  v7 = 0;
  v8 = 0;
  if ( -[DLWKcpSession nocomp](self, "nocomp") )
  {
    -[DLWKcpSession kcpSend:length:](self, "kcpSend:length:", v6, 8);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
    -[DLWSnappyStreamWriter input:length:](v5, "input:length:", v6, 8);
    objc_release(v5);
  }
}