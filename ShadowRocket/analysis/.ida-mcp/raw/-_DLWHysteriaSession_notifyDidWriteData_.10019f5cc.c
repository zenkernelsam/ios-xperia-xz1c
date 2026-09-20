// -[DLWHysteriaSession notifyDidWriteData] @ 0x10019f5cc size=0x138
void __cdecl -[DLWHysteriaSession notifyDidWriteData](DLWHysteriaSession *self, SEL a2)
{
  DLWMuxSessionDelegate *v3; // x0
  DLWMuxSessionDelegate *v4; // x19
  DLWHysteriaWritePacket *currentWrite; // x2
  _BOOL4 closePending; // w24
  __int64 streamId; // x21
  _BOOL8 datagram; // x22
  OS_dispatch_queue *v9; // x21
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v4 = v3;
  if ( v3 )
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
      v3,
      "muxSession:didWriteDataWithStreamId:",
      self,
      self->currentWrite->streamId);
  currentWrite = self->currentWrite;
  closePending = currentWrite->closePending;
  streamId = currentWrite->streamId;
  datagram = currentWrite->datagram;
  if ( currentWrite->bytesDone && !datagram )
  {
    -[NSMutableArray addObject:](self->ackQueue, "addObject:");
    currentWrite = self->currentWrite;
  }
  self->currentWrite = 0;
  objc_release(currentWrite);
  if ( closePending )
    -[DLWHysteriaSession closeStreamWithId:isDatagram:](self, "closeStreamWithId:isDatagram:", streamId, datagram);
  if ( -[NSMutableArray count](self->writeQueue, "count") )
  {
    -[DLWHysteriaSession updateFlushTimer](self, "updateFlushTimer");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10019F704;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async((dispatch_queue_t)v9, block);
    objc_release(v9);
  }
  else
  {
    -[DLWHysteriaSession flushEgress](self, "flushEgress");
  }
  objc_release(v4);
}