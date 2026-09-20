// -[DLWMuxSocket initWithServer:delegate:delegateQueue:] @ 0x10004ca98
DLWMuxSocket *__cdecl -[DLWMuxSocket initWithServer:delegate:delegateQueue:](
        DLWMuxSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v9; // x19
  id v10; // x20
  id v11; // x21
  DLWMuxSocket *v12; // x0
  DLWMuxSocket *v13; // x22
  OS_dispatch_queue *v14; // x0
  OS_dispatch_queue *socketQueue; // x8
  GCDAsyncWritePacket *currentWrite; // x0
  GCDAsyncReadPacket *currentRead; // x0
  GCDAsyncSocketPreBuffer *v18; // x0
  GCDAsyncSocketPreBuffer *preBuffer; // x8
  objc_super v21; // [xsp+0h] [xbp-40h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v21.receiver = self;
  v21.super_class = (Class)&OBJC_CLASS___DLWMuxSocket;
  v12 = -[DLWMuxSocket init](&v21, "init");
  v13 = v12;
  if ( v12 )
  {
    objc_storeStrong((id *)&v12->server, a3);
    objc_storeWeak((id *)&v13->delegate, v10);
    objc_storeStrong((id *)&v13->delegateQueue, a5);
    v13->stateIndex = 0;
    v14 = (OS_dispatch_queue *)objc_retainAutoreleasedReturnValue((id)sub_10000A804());
    socketQueue = v13->socketQueue;
    v13->socketQueue = v14;
    objc_release(socketQueue);
    currentWrite = v13->currentWrite;
    v13->currentWrite = 0;
    objc_release(currentWrite);
    currentRead = v13->currentRead;
    v13->currentRead = 0;
    objc_release(currentRead);
    v18 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            0x2000);
    preBuffer = v13->preBuffer;
    v13->preBuffer = v18;
    objc_release(preBuffer);
    -[DLWMuxSocket updateDelegateFlags](v13, "updateDelegateFlags");
  }
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  return v13;
}
