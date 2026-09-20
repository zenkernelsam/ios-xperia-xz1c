// -[DLWUdpSocket initWithSocketId:delegate:queue:] @ 0x10001ebbc
DLWUdpSocket *__cdecl -[DLWUdpSocket initWithSocketId:delegate:queue:](DLWUdpSocket *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWUdpSocket *v11; // x0
  DLWUdpSocket *v12; // x22
  NSMutableArray *v13; // x23
  GCDAsyncSocketPreBuffer *v14; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  objc_super v17; // [xsp+0h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v17.receiver = self;
  v17.super_class = (Class)&OBJC_CLASS___DLWUdpSocket;
  v11 = -[DLWUdpSocket init](&v17, "init");
  v12 = v11;
  if ( v11 )
  {
    v11->socketFD = -1;
    -[DLWUdpSocket setLastActive:](v11, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWUdpSocket setQueue:](v12, "setQueue:", v10);
    v13 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", 5));
    -[DLWUdpSocket setPendingPackets:](v12, "setPendingPackets:", v13);
    objc_release(v13);
    -[DLWUdpSocket setSocketId:](v12, "setSocketId:", v8);
    objc_storeWeak((id *)&v12->delegate, v9);
    v14 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            1500);
    readBuffer = v12->readBuffer;
    v12->readBuffer = v14;
    objc_release(readBuffer);
    v12->IsOnSocketQueueOrTargetQueueKey = &v12->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific((dispatch_queue_t)v12->_queue, &v12->IsOnSocketQueueOrTargetQueueKey, v12, 0);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
