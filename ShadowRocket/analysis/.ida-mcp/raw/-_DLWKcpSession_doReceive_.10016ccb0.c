// -[DLWKcpSession doReceive] @ 0x10016ccb0 size=0x190
void __cdecl -[DLWKcpSession doReceive](DLWKcpSession *self, SEL a2)
{
  __int64 v3; // x0
  unsigned __int64 v4; // x20
  char *v5; // x2
  DLWNetworkUsage *v6; // x21
  int *v7; // x0
  NSString *v8; // x21

  v3 = recv(self->socketFD, self->readBuffer, 0x5DCu, 0);
  v4 = v3;
  if ( v3 >= 1 )
  {
    -[DLWKcpSession setLastActive:](
      self,
      "setLastActive:",
      sub_10016CE58(-[DLWKcpSession setNoops:](self, "setNoops:", 0)));
    if ( -[DLWKcpSession bytesAvailable](self, "bytesAvailable") <= v4 )
      v5 = 0;
    else
      v5 = (char *)-[DLWKcpSession bytesAvailable](self, "bytesAvailable") - v4;
    -[DLWKcpSession setBytesAvailable:](self, "setBytesAvailable:", v5);
    -[DLWKcpSession update:length:](self, "update:length:", self->readBuffer, v4);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyInBytes:](v6, "proxyInBytes:", v4);
    objc_release(v6);
    if ( -[DLWKcpSession bytesAvailable](self, "bytesAvailable") )
    {
      -[DLWKcpSession doReceive](self, "doReceive");
      return;
    }
    goto LABEL_10;
  }
  if ( !v3 || (v3 = (__int64)__error(), *(_DWORD *)v3 == 35) )
  {
    -[DLWKcpSession setLastActive:](self, "setLastActive:", sub_10016CE58(v3));
LABEL_10:
    -[DLWKcpSession resumeReadSource](self, "resumeReadSource");
    return;
  }
  -[DLWKcpSession setBytesAvailable:](self, "setBytesAvailable:", 0);
  v7 = __error();
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("kcp connect error => %s"),
           strerror(*v7)));
  -[DLWKcpSession closeWithReason:](self, "closeWithReason:", v8);
  objc_release(v8);
}