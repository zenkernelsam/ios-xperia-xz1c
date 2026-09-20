// -[DLWLwipSocket initWithContext:delegate:delegateQueue:] @ 0x10000e7dc
DLWLwipSocket *__cdecl -[DLWLwipSocket initWithContext:delegate:delegateQueue:](
        DLWLwipSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v9; // x19
  id v10; // x20
  id v11; // x21
  DLWLwipSocket *v12; // x0
  DLWLwipSocket *v13; // x22
  __int64 v14; // x0
  OS_dispatch_queue *v15; // x0
  OS_dispatch_queue *socketQueue; // x8
  NSMutableArray *v17; // x0
  NSMutableArray *readQueue; // x8
  NSMutableArray *v19; // x0
  NSMutableArray *writeQueue; // x8
  NSMutableData *v21; // x0
  NSMutableData *tlsPlainBuffer; // x8
  objc_super v24; // [xsp+0h] [xbp-40h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v24.receiver = self;
  v24.super_class = (Class)&OBJC_CLASS___DLWLwipSocket;
  v12 = -[DLWLwipSocket init](&v24, "init");
  v13 = v12;
  if ( v12 )
  {
    objc_storeStrong((id *)&v12->context, a3);
    v13->netif = (netif *)objc_msgSend(v9, "netif");
    objc_storeWeak((id *)&v13->delegate, v10);
    objc_storeStrong((id *)&v13->delegateQueue, a5);
    v15 = (OS_dispatch_queue *)objc_retainAutoreleasedReturnValue((id)sub_1000B81E8(v14));
    socketQueue = v13->socketQueue;
    v13->socketQueue = v15;
    objc_release(socketQueue);
    v17 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    readQueue = v13->readQueue;
    v13->readQueue = v17;
    objc_release(readQueue);
    v19 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    writeQueue = v13->writeQueue;
    v13->writeQueue = v19;
    objc_release(writeQueue);
    v13->alternateAddressDelay = 0.3;
    *(_OWORD *)&v13->incomingPbufHead = 0u;
    *(_OWORD *)&v13->incomingPbufOffset = 0u;
    v13->delayedTcpRecvedBytes = 0;
    v21 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    tlsPlainBuffer = v13->tlsPlainBuffer;
    v13->tlsPlainBuffer = v21;
    objc_release(tlsPlainBuffer);
  }
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  return v13;
}
