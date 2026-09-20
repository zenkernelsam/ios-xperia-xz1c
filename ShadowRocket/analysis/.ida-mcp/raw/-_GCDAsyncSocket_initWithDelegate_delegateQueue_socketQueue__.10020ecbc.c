// -[GCDAsyncSocket initWithDelegate:delegateQueue:socketQueue:] @ 0x10020ecbc
GCDAsyncSocket *__cdecl -[GCDAsyncSocket initWithDelegate:delegateQueue:socketQueue:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  GCDAsyncSocket *v11; // x0
  GCDAsyncSocket *v12; // x22
  NSURL *socketUrl; // x0
  dispatch_queue_t v14; // x0
  dispatch_queue_t v15; // x8
  OS_dispatch_queue *socketQueue; // x0
  GCDAsyncWritePacket *currentWrite; // x0
  GCDAsyncReadPacket *currentRead; // x0
  objc_super v20; // [xsp+0h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v20.receiver = self;
  v20.super_class = (Class)&OBJC_CLASS___GCDAsyncSocket;
  v11 = -[GCDAsyncSocket init](&v20, "init");
  v12 = v11;
  if ( v11 )
  {
    objc_storeWeak((id *)&v11->delegate, v8);
    -[GCDAsyncSocket updateDelegateFlags](v12, "updateDelegateFlags");
    objc_storeStrong((id *)&v12->delegateQueue, a4);
    *(_QWORD *)&v12->socket4FD = -1;
    v12->socketUN = -1;
    socketUrl = v12->socketUrl;
    v12->socketUrl = 0;
    objc_release(socketUrl);
    v12->stateIndex = 0;
    v12->config |= 0x200u;
    if ( v10 )
      v14 = (dispatch_queue_t)objc_retain(v10);
    else
      v14 = dispatch_queue_create((const char *)objc_msgSend(CFSTR("GCDAsyncSocket"), "UTF8String"), 0);
    v15 = v14;
    socketQueue = v12->socketQueue;
    v12->socketQueue = (OS_dispatch_queue *)v15;
    objc_release(socketQueue);
    v12->IsOnSocketQueueOrTargetQueueKey = &v12->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific((dispatch_queue_t)v12->socketQueue, &v12->IsOnSocketQueueOrTargetQueueKey, v12, 0);
    currentWrite = v12->currentWrite;
    v12->currentWrite = 0;
    objc_release(currentWrite);
    currentRead = v12->currentRead;
    v12->currentRead = 0;
    objc_release(currentRead);
    v12->alternateAddressDelay = 0.3;
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
