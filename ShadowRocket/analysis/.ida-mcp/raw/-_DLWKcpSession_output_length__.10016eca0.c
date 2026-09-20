// -[DLWKcpSession output:length:] @ 0x10016eca0 size=0x1cc
void __cdecl -[DLWKcpSession output:length:](DLWKcpSession *self, SEL a2, const void *a3, unsigned __int64 a4)
{
  ssize_t v7; // x0
  DLWNetworkUsage *v8; // x20
  int v9; // w21
  NSString *v10; // x19

  if ( self->socketFD != -1 )
  {
    if ( -[GCDLinkedListQueue count](self->pendingPackets, "count") )
    {
      -[DLWKcpSession enqueuePendingPacket:length:](self, "enqueuePendingPacket:length:", a3, a4);
      return;
    }
    v7 = send(self->socketFD, a3, a4, 0);
    if ( v7 == a4 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", a4);
LABEL_9:
      objc_release(v8);
      return;
    }
    if ( (v7 & 0x8000000000000000LL) == 0 )
    {
      v9 = 40;
LABEL_8:
      v8 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("send error => %s"),
               strerror(v9)));
      -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v8);
      goto LABEL_9;
    }
    v9 = *__error();
    if ( v9 != 55 && v9 != 35 )
      goto LABEL_8;
    -[DLWKcpSession enqueuePendingPacket:length:](self, "enqueuePendingPacket:length:", a3, a4);
    if ( v9 == 35 )
      -[DLWKcpSession waitForSocketWritable](self, "waitForSocketWritable");
    else
      -[DLWKcpSession schedulePendingRetry](self, "schedulePendingRetry");
    -[DLWKcpSession resumeReadSource](self, "resumeReadSource");
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWNetworkUsage log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("kcp session <%@> send blocked => %s"),
        v10,
        strerror(v9));
      objc_release(v10);
      goto LABEL_9;
    }
  }
}