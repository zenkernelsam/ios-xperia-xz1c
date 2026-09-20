// -[DLWTUICSession notifyDidWriteData] @ 0x1000984b0 size=0x118
void __cdecl -[DLWTUICSession notifyDidWriteData](DLWTUICSession *self, SEL a2)
{
  DLWMuxSessionDelegate *v3; // x0
  DLWMuxSessionDelegate *v4; // x19
  DLWTUICWritePacket *currentWrite; // x2
  OS_dispatch_queue *v6; // x20
  _QWORD v7[4]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
  v4 = v3;
  if ( v3 )
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
      v3,
      "muxSession:didWriteDataWithStreamId:",
      self,
      self->currentWrite->streamId);
  currentWrite = self->currentWrite;
  if ( currentWrite->bytesDone && !currentWrite->skiping )
  {
    -[NSMutableArray addObject:](self->ackQueue, "addObject:");
    currentWrite = self->currentWrite;
  }
  self->currentWrite = 0;
  objc_release(currentWrite);
  objc_initWeak(&location, self);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000985DC;
  v7[3] = &unk_100718478;
  objc_copyWeak(&v8, &location);
  dispatch_async((dispatch_queue_t)v6, v7);
  objc_release(v6);
  objc_destroyWeak(&v8);
  objc_destroyWeak(&location);
  objc_release(v4);
}