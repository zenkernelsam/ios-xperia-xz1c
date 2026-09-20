// -[DLWMkcpConnection initWithConfig:delegate:queue:] @ 0x10044bcc4
DLWMkcpConnection *__cdecl -[DLWMkcpConnection initWithConfig:delegate:queue:](
        DLWMkcpConnection *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWMkcpConnection *v11; // x0
  DLWMkcpConnection *v12; // x22
  void *v13; // x23
  void *v14; // x23
  void *v15; // x23
  NSMutableData *v16; // x23
  DLWMkcpRoundTripInfo *v17; // x23
  DLWMkcpReceivingWorker *v18; // x23
  DLWMkcpSendingWorker *v19; // x23
  NSObject *v20; // x23
  objc_super v22; // [xsp+0h] [xbp-50h] BYREF
  timeval v23; // [xsp+10h] [xbp-40h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWMkcpConnection;
  v11 = -[DLWMkcpConnection init](&v22, "init");
  v12 = v11;
  if ( v11 )
  {
    v11->socketFD = -1;
    -[DLWMkcpConnection setDelegate:](v11, "setDelegate:", v9);
    -[DLWMkcpConnection setQueue:](v12, "setQueue:", v10);
    -[DLWMkcpConnection setConfig:](v12, "setConfig:", v8);
    -[DLWMkcpConnection setConversation:](v12, "setConversation:", (unsigned __int16)arc4random_uniform(0xFFFFu));
    gettimeofday(&v23, 0);
    -[DLWMkcpConnection setSince:](v12, "setSince:", 1000 * v23.tv_sec + v23.tv_usec / 1000);
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "security"));
    -[DLWMkcpConnection setOverhead:](v12, "setOverhead:", objc_msgSend(v13, "overhead"));
    objc_release(v13);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "obfs"));
    objc_release(v14);
    if ( v14 )
    {
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "obfs"));
      -[DLWMkcpConnection setOverhead:](
        v12,
        "setOverhead:",
        -[DLWMkcpConnection overhead](v12, "overhead") + (unsigned int)objc_msgSend(v15, "size"));
      objc_release(v15);
    }
    -[DLWMkcpConnection setMss:](
      v12,
      "setMss:",
      (unsigned int)objc_msgSend(v8, "mtu") - -[DLWMkcpConnection overhead](v12, "overhead") - 18);
    v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 2048));
    -[DLWMkcpConnection setBuffer:](v12, "setBuffer:", v16);
    objc_release(v16);
    v17 = -[DLWMkcpRoundTripInfo initWithMinRtt:](
            objc_alloc(&OBJC_CLASS___DLWMkcpRoundTripInfo),
            "initWithMinRtt:",
            objc_msgSend(v8, "tti"));
    -[DLWMkcpConnection setRoundTrip:](v12, "setRoundTrip:", v17);
    objc_release(v17);
    v18 = -[DLWMkcpReceivingWorker initWithConnection:](
            objc_alloc(&OBJC_CLASS___DLWMkcpReceivingWorker),
            "initWithConnection:",
            v12);
    -[DLWMkcpConnection setReceivingWorker:](v12, "setReceivingWorker:", v18);
    objc_release(v18);
    v19 = -[DLWMkcpSendingWorker initWithConnection:](
            objc_alloc(&OBJC_CLASS___DLWMkcpSendingWorker),
            "initWithConnection:",
            v12);
    -[DLWMkcpConnection setSendingWorker:](v12, "setSendingWorker:", v19);
    objc_release(v19);
    v12->IsOnSocketQueueOrTargetQueueKey = &v12->IsOnSocketQueueOrTargetQueueKey;
    v20 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](v12, "queue"));
    dispatch_queue_set_specific(v20, v12->IsOnSocketQueueOrTargetQueueKey, v12, 0);
    objc_release(v20);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
