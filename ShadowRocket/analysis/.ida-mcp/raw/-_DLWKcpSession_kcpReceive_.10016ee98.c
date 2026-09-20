// -[DLWKcpSession kcpReceive] @ 0x10016ee98 size=0x1ec
bool __cdecl -[DLWKcpSession kcpReceive](DLWKcpSession *self, SEL a2)
{
  __int64 v3; // x20
  __int64 v4; // x21
  unsigned __int64 v5; // x21
  char *v6; // x22
  DLWSnappyStreamReader *v7; // x20
  DLWLogger *v9; // x20
  NSString *v10; // x22
  NSMutableIndexSet *v11; // x20
  void *v12; // x21

  if ( !self->kcp )
    return 0;
  if ( -[DLWKcpSession kcpBytesAvailable](self, "kcpBytesAvailable") >= 1 )
  {
    while ( 1 )
    {
      v3 = -[DLWKcpSession kcpBytesAvailable](self, "kcpBytesAvailable");
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", (int)v3);
      v4 = ikcp_recv(self->kcp, -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"), v3);
      if ( (v4 & 0x80000000) != 0 )
        break;
      -[DLWKcpSession setKcpBytesAvailable:](
        self,
        "setKcpBytesAvailable:",
        -[DLWKcpSession kcpBytesAvailable](self, "kcpBytesAvailable") - (unsigned int)v4);
      -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", (unsigned int)v4);
      v5 = -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
      v6 = -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer");
      if ( -[DLWKcpSession nocomp](self, "nocomp") )
      {
        -[DLWKcpSession parseMuxBuffer:length:](self, "parseMuxBuffer:length:", v6, v5);
      }
      else
      {
        v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession reader](self, "reader"));
        -[DLWSnappyStreamReader input:length:](v7, "input:length:", v6, v5);
        objc_release(v7);
      }
      if ( (self->flags & 0x40) != 0 )
        return 0;
      -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v5);
      if ( -[DLWKcpSession kcpBytesAvailable](self, "kcpBytesAvailable") <= 0 )
        goto LABEL_13;
    }
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("kcp session <%@> ikcp_recv nread error => %d"), v10, v4);
      objc_release(v10);
      objc_release(v9);
    }
  }
LABEL_13:
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
  v12 = -[NSMutableIndexSet count](v11, "count");
  objc_release(v11);
  if ( v12 )
    -[DLWKcpSession handshakeQueueStreams](self, "handshakeQueueStreams");
  return 1;
}