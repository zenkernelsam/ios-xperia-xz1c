// -[DLWKcpSession cleanup] @ 0x10016d500 size=0x210
void __cdecl -[DLWKcpSession cleanup](DLWKcpSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  OS_dispatch_source *v4; // x20
  OS_dispatch_source *v5; // x20
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  int socketFD; // w0
  DLWSnappyStreamWriter *v9; // x20
  DLWSnappyStreamWriter *v10; // x20
  DLWSnappyStreamReader *v11; // x20
  DLWSnappyStreamReader *v12; // x20
  DLWKcpWritePacket *currentWrite; // x0

  if ( (self->flags & 0x40) == 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession flushTimer](self, "flushTimer"));
    -[DLWDispatchTimer stop](v3, "stop");
    objc_release(v3);
    -[DLWKcpSession setFlushTimer:](self, "setFlushTimer:", 0);
    self->flags = self->flags & 0xFFFFFFBE | 0x40;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession readSource](self, "readSource"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession readSource](self, "readSource"));
      dispatch_source_cancel((dispatch_source_t)v5);
      objc_release(v5);
      -[DLWKcpSession resumeReadSource](self, "resumeReadSource");
      -[DLWKcpSession setReadSource:](self, "setReadSource:", 0);
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
      dispatch_source_cancel((dispatch_source_t)v7);
      objc_release(v7);
      -[DLWKcpSession resumeWriteSource](self, "resumeWriteSource");
      -[DLWKcpSession setWriteSource:](self, "setWriteSource:", 0);
    }
    socketFD = self->socketFD;
    if ( socketFD != -1 )
    {
      close(socketFD);
      self->socketFD = -1;
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writer](self, "writer"));
      -[DLWSnappyStreamWriter reset](v10, "reset");
      objc_release(v10);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession reader](self, "reader"));
    objc_release(v11);
    if ( v11 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession reader](self, "reader"));
      -[DLWSnappyStreamReader reset](v12, "reset");
      objc_release(v12);
    }
    -[GCDAsyncSocketPreBuffer reset](self->preBuffer, "reset");
    -[GCDAsyncSocketPreBuffer reset](self->kcpBuffer, "reset");
    -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
    -[GCDLinkedListQueue removeAllObjects](self->pendingPackets, "removeAllObjects");
    self->pendingBytes = 0;
    currentWrite = self->currentWrite;
    self->currentWrite = 0;
    objc_release(currentWrite);
  }
}