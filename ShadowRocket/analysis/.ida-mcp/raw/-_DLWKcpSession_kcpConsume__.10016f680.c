// -[DLWKcpSession kcpConsume:] @ 0x10016f680 size=0x110
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWKcpSession kcpConsume:](DLWKcpSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  DLWLogger *v5; // x21
  NSString *v6; // x22
  DLWSnappyStreamWriter *v7; // x20
  _BYTE v8[2]; // [xsp+10h] [xbp-30h] BYREF
  __int16 v9; // [xsp+12h] [xbp-2Eh]
  unsigned int v10; // [xsp+14h] [xbp-2Ch]
  int v11; // [xsp+18h] [xbp-28h]
  int v12; // [xsp+1Ch] [xbp-24h]

  v3 = *(_QWORD *)&a3;
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("kcp session <%@> send window update => %u"), v6, v3);
    objc_release(v6);
    objc_release(v5);
  }
  v8[0] = -[DLWKcpSession kcpVersion](self, "kcpVersion");
  v8[1] = 4;
  v9 = 8;
  v10 = -[DLWMuxSession streamId](self, "streamId");
  v11 = v3;
  v12 = 0x200000;
  if ( -[DLWKcpSession nocomp](self, "nocomp") )
  {
    -[DLWKcpSession kcpSend:length:](self, "kcpSend:length:", v8, 16);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
    -[DLWSnappyStreamWriter input:length:](v7, "input:length:", v8, 16);
    objc_release(v7);
  }
}