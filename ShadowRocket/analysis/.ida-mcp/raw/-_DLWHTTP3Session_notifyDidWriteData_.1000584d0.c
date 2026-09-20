// -[DLWHTTP3Session notifyDidWriteData] @ 0x1000584d0 size=0x168
void __cdecl -[DLWHTTP3Session notifyDidWriteData](DLWHTTP3Session *self, SEL a2)
{
  __int64 streamId; // x20
  DLWHTTP3WritePacket *currentWrite; // x0
  unsigned int flags; // w9
  DLWDispatchUDPSocket *v6; // x21
  DLWDispatchUDPSocket *v7; // x21
  DLWDispatchUDPSocket *v8; // x21
  DLWMuxSessionDelegate *v9; // x21
  OS_dispatch_queue *v10; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-48h] BYREF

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
      -[DLWHTTP3Session updateFlushTimer](self, "updateFlushTimer");
      v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
      -[DLWDispatchUDPSocket setCanAcceptBytes:](v6, "setCanAcceptBytes:", 0);
      objc_release(v6);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
      -[DLWDispatchUDPSocket suspendWriteSource](v7, "suspendWriteSource");
      objc_release(v7);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
      -[DLWDispatchUDPSocket resumeReadSource](v8, "resumeReadSource");
      objc_release(v8);
    }
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
    v9,
    "muxSession:didWriteDataWithStreamId:",
    self,
    streamId);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100058638;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)v10, block);
  objc_release(v10);
}