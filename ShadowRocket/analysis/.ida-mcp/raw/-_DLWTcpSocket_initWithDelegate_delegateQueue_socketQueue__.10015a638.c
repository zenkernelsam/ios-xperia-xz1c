// -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:] @ 0x10015a638
DLWTcpSocket *__cdecl -[DLWTcpSocket initWithDelegate:delegateQueue:socketQueue:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v9; // x19
  id v10; // x20
  id v11; // x21
  DLWTcpSocket *v12; // x0
  DLWTcpSocket *v13; // x22
  dispatch_queue_t v14; // x0
  dispatch_queue_t v15; // x8
  OS_dispatch_queue *localSocketQueue; // x0
  objc_super v18; // [xsp+0h] [xbp-40h] BYREF

  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  v11 = objc_retain(a5);
  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWTcpSocket;
  v12 = -[DLWTcpSocket init](&v18, "init");
  v13 = v12;
  if ( v12 )
  {
    objc_storeStrong((id *)&v12->_externalDelegate, a3);
    objc_storeStrong((id *)&v13->_localDelegateQueue, a4);
    v13->IsOnSocketQueueOrTargetQueueKey = &v13->IsOnSocketQueueOrTargetQueueKey;
    if ( v11 )
      v14 = (dispatch_queue_t)objc_retain(v11);
    else
      v14 = dispatch_queue_create("DLWTcpSocket.socketQueue", 0);
    v15 = v14;
    localSocketQueue = v13->_localSocketQueue;
    v13->_localSocketQueue = (OS_dispatch_queue *)v15;
    objc_release(localSocketQueue);
    dispatch_queue_set_specific((dispatch_queue_t)v13->_localSocketQueue, v13->IsOnSocketQueueOrTargetQueueKey, v13, 0);
  }
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  return v13;
}
