// -[DLWKcpSession kcpInput:length:] @ 0x10016f40c size=0x11c
bool __cdecl -[DLWKcpSession kcpInput:length:](DLWKcpSession *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  IKCPCB *kcp; // x0
  __int64 v7; // x21
  IKCPCB *v8; // x22
  __int64 v9; // x0
  __int64 v10; // x0
  DLWLogger *v11; // x22
  NSString *v12; // x20

  kcp = self->kcp;
  if ( kcp )
  {
    if ( (self->flags & 0x40) == 0 )
    {
      v7 = ikcp_input((int)kcp, (int)a3, a4);
      v8 = self->kcp;
      v9 = sub_10016CE58(v7);
      ikcp_update(v8, v9);
      v10 = ikcp_peeksize(self->kcp);
      if ( (int)v10 >= 1 )
      {
        -[DLWKcpSession setKcpBytesAvailable:](self, "setKcpBytesAvailable:", v10);
        -[DLWKcpSession kcpReceive](self, "kcpReceive");
      }
      if ( (v7 & 0x80000000) == 0 )
      {
        LOBYTE(kcp) = 1;
        return (char)kcp;
      }
      if ( byte_100804E10 == 1 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v11, "log:format:", 0, CFSTR("kcp session <%@> input error => %d < %ld"), v12, v7, a4);
        objc_release(v12);
        objc_release(v11);
      }
    }
    LOBYTE(kcp) = 0;
  }
  return (char)kcp;
}