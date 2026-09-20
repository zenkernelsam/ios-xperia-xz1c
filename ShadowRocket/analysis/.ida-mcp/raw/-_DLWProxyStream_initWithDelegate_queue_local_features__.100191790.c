// -[DLWProxyStream initWithDelegate:queue:local:features:] @ 0x100191790
DLWProxyStream *__cdecl -[DLWProxyStream initWithDelegate:queue:local:features:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int16 a6)
{
  id v10; // x19
  NSObject *v11; // x20
  id v12; // x21
  DLWProxyStream *v13; // x0
  DLWProxyStream *v14; // x22
  void *v15; // x23
  GCDAsyncSocket *v16; // x23
  DLWChainSocket *v17; // x23
  OS_dispatch_queue *v18; // x24
  OS_dispatch_queue *v19; // x25
  DLWChainSocket *v20; // x23
  objc_super v22; // [xsp+0h] [xbp-50h] BYREF

  v10 = objc_retain(a3);
  v11 = (NSObject *)objc_retain(a4);
  v12 = objc_retain(a5);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWProxyStream;
  v13 = -[DLWScriptStream init](&v22, "init");
  v14 = v13;
  if ( v13 )
  {
    v13->IsOnSocketQueueOrTargetQueueKey = &v13->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific(v11, &v13->IsOnSocketQueueOrTargetQueueKey, v13, 0);
    v14->_features = a6;
    if ( (a6 & 2) != 0 )
    {
      -[DLWScriptStream setSrcIP:](v14, "setSrcIP:", CFSTR("127.0.0.1"));
    }
    else
    {
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "connectedHost"));
      -[DLWScriptStream setSrcIP:](v14, "setSrcIP:", v15);
      objc_release(v15);
    }
    -[DLWProxyStream setDelegate:](v14, "setDelegate:", v10);
    -[DLWBaseStream setQueue:](v14, "setQueue:", v11);
    -[DLWProxyStream setLocal:](v14, "setLocal:", v12);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](v14, "local"));
    -[GCDAsyncSocket synchronouslySetDelegate:delegateQueue:](v16, "synchronouslySetDelegate:delegateQueue:", v14, v11);
    objc_release(v16);
    v17 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v14, "queue"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v14, "queue"));
    v20 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            v17,
            "initWithDelegate:delegateQueue:socketQueue:",
            v14,
            v18,
            v19);
    -[DLWBaseStream setRemote:](v14, "setRemote:", v20);
    objc_release(v20);
    objc_release(v19);
    objc_release(v18);
    -[DLWProxyStream readLocalDataWithTag:maxLength:](v14, "readLocalDataWithTag:maxLength:", -1, 2048);
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v14;
}
