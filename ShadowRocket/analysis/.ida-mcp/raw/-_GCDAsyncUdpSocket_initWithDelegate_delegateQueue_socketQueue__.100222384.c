// -[GCDAsyncUdpSocket initWithDelegate:delegateQueue:socketQueue:] @ 0x100222384
GCDAsyncUdpSocket *__cdecl -[GCDAsyncUdpSocket initWithDelegate:delegateQueue:socketQueue:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  GCDAsyncUdpSocket *v11; // x0
  GCDAsyncUdpSocket *v12; // x22
  dispatch_queue_t v13; // x0
  dispatch_queue_t v14; // x8
  OS_dispatch_queue *socketQueue; // x0
  GCDAsyncUdpSendPacket *currentSend; // x0
  NSMutableArray *v17; // x0
  NSMutableArray *sendQueue; // x8
  objc_super v20; // [xsp+0h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v20.receiver = self;
  v20.super_class = (Class)&OBJC_CLASS___GCDAsyncUdpSocket;
  v11 = -[GCDAsyncUdpSocket init](&v20, "init");
  v12 = v11;
  if ( v11 )
  {
    objc_storeWeak(&v11->delegate, v8);
    if ( v9 )
      objc_storeStrong((id *)&v12->delegateQueue, a4);
    v12->max4ReceiveSize = -1;
    v12->max6ReceiveSize = 0xFFFF;
    v12->maxSendSize = -1;
    *(_QWORD *)&v12->socket4FD = -1;
    if ( v10 )
      v13 = (dispatch_queue_t)objc_retain(v10);
    else
      v13 = dispatch_queue_create((const char *)objc_msgSend(CFSTR("GCDAsyncUdpSocket"), "UTF8String"), 0);
    v14 = v13;
    socketQueue = v12->socketQueue;
    v12->socketQueue = (OS_dispatch_queue *)v14;
    objc_release(socketQueue);
    v12->IsOnSocketQueueOrTargetQueueKey = &v12->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific((dispatch_queue_t)v12->socketQueue, &v12->IsOnSocketQueueOrTargetQueueKey, v12, 0);
    currentSend = v12->currentSend;
    v12->currentSend = 0;
    objc_release(currentSend);
    v17 = +[NSMutableArray new](&OBJC_CLASS___NSMutableArray, "new");
    sendQueue = v12->sendQueue;
    v12->sendQueue = v17;
    objc_release(sendQueue);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
