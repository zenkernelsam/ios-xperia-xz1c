// -[DLWXHTTP3Socket notifyDidWriteData] @ 0x1001c8b24
void __cdecl -[DLWXHTTP3Socket notifyDidWriteData](DLWXHTTP3Socket *self, SEL a2)
{
  __int64 streamId; // x19
  DLWXHTTPWritePacket *currentWrite; // x0
  unsigned int flags; // w9
  DLWDispatchUDPSocket *v6; // x21
  DLWDispatchUDPSocket *v7; // x21
  DLWDispatchUDPSocket *v8; // x21
  DLWXHTTPSession *v9; // x21
  DLWMuxSessionDelegate *v10; // x22
  DLWXHTTPSession *v11; // x20

  streamId = self->currentWrite->streamId;
  -[NSMutableArray addObject:](self->ackQueue, "addObject:");
  currentWrite = self->currentWrite;
  self->currentWrite = 0;
  objc_release(currentWrite);
  if ( (unsigned __int64)-[NSMutableArray count](self->ackQueue, "count") >= 0x41 )
  {
    flags = self->flags;
    if ( (flags & 0x80) == 0 )
    {
      self->flags = flags | 0x80;
      -[DLWXHTTP3Socket updateFlushTimer](self, "updateFlushTimer");
      v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
      -[DLWDispatchUDPSocket setCanAcceptBytes:](v6, "setCanAcceptBytes:", 0);
      objc_release(v6);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
      -[DLWDispatchUDPSocket suspendWriteSource](v7, "suspendWriteSource");
      objc_release(v7);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
      -[DLWDispatchUDPSocket resumeReadSource](v8, "resumeReadSource");
      objc_release(v8);
    }
  }
  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v9, "delegate"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
      v10,
      "muxSession:didWriteDataWithStreamId:",
      v11,
      streamId);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
  }
}
