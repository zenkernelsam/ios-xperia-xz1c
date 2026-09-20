// -[DLWQuicSocket initWithDelegate:delegateQueue:socketQueue:] @ 0x10003cd50
DLWQuicSocket *__cdecl -[DLWQuicSocket initWithDelegate:delegateQueue:socketQueue:](
        DLWQuicSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWQuicSocket *v11; // x0
  DLWQuicSocket *v12; // x22
  dispatch_queue_t v13; // x0
  dispatch_queue_t v14; // x8
  OS_dispatch_queue *socketQueue; // x0
  __int64 v16; // x1
  __int64 v17; // x0
  NSMutableArray *readQueue; // x8
  GCDAsyncReadPacket *currentRead; // x0
  __int64 v20; // x1
  __int64 v21; // x0
  NSMutableArray *writeQueue; // x8
  GCDAsyncWritePacket *currentWrite; // x0
  GCDAsyncSocketPreBuffer *v24; // x0
  GCDAsyncSocketPreBuffer *preBuffer; // x8
  GCDAsyncSocketPreBuffer *v26; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  objc_super v29; // [xsp+0h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v29.receiver = self;
  v29.super_class = (Class)&OBJC_CLASS___DLWQuicSocket;
  v11 = -[DLWQuicSocket init](&v29, "init");
  v12 = v11;
  if ( v11 )
  {
    objc_storeWeak((id *)&v11->delegate, v8);
    objc_storeStrong((id *)&v12->delegateQueue, a4);
    *(_QWORD *)&v12->socket4FD = -1;
    v12->stateIndex = 0;
    v12->quicVersion = 1;
    if ( v10 )
      v13 = (dispatch_queue_t)objc_retain(v10);
    else
      v13 = dispatch_queue_create((const char *)objc_msgSend(CFSTR("GCDAsyncSocket"), "UTF8String"), 0);
    v14 = v13;
    socketQueue = v12->socketQueue;
    v12->socketQueue = (OS_dispatch_queue *)v14;
    objc_release(socketQueue);
    v12->IsOnSocketQueueOrTargetQueueKey = &v12->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific((dispatch_queue_t)v12->socketQueue, &v12->IsOnSocketQueueOrTargetQueueKey, v12, 0);
    v17 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v16);
    readQueue = v12->readQueue;
    v12->readQueue = (NSMutableArray *)v17;
    objc_release(readQueue);
    currentRead = v12->currentRead;
    v12->currentRead = 0;
    objc_release(currentRead);
    v21 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v20);
    writeQueue = v12->writeQueue;
    v12->writeQueue = (NSMutableArray *)v21;
    objc_release(writeQueue);
    currentWrite = v12->currentWrite;
    v12->currentWrite = 0;
    objc_release(currentWrite);
    v24 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            4096);
    preBuffer = v12->preBuffer;
    v12->preBuffer = v24;
    objc_release(preBuffer);
    v26 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            1500);
    readBuffer = v12->readBuffer;
    v12->readBuffer = v26;
    objc_release(readBuffer);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
