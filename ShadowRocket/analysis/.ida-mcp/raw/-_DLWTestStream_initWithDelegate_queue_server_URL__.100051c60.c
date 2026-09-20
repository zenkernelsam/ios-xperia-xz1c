// -[DLWTestStream initWithDelegate:queue:server:URL:] @ 0x100051c60
DLWTestStream *__cdecl -[DLWTestStream initWithDelegate:queue:server:URL:](
        DLWTestStream *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  NSObject *v11; // x20
  id v12; // x21
  id v13; // x22
  DLWTestStream *v14; // x0
  DLWTestStream *v15; // x23
  unsigned int v16; // w9
  NSNumber *v17; // x0
  NSNumber *uuid; // x8
  DLWChainSocket *v19; // x24
  DLWBackend *v20; // x24
  objc_super v22; // [xsp+0h] [xbp-40h] BYREF

  v10 = objc_retain(a3);
  v11 = (NSObject *)objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWTestStream;
  v14 = -[DLWTestStream init](&v22, "init");
  v15 = v14;
  if ( v14 )
  {
    v14->IsOnSocketQueueOrTargetQueueKey = &v14->IsOnSocketQueueOrTargetQueueKey;
    dispatch_queue_set_specific(v11, &v14->IsOnSocketQueueOrTargetQueueKey, v14, 0);
    objc_storeWeak((id *)&v15->_delegate, v10);
    do
      v16 = __ldxr((unsigned int *)&dword_100801474);
    while ( __stxr(v16 + 1, (unsigned int *)&dword_100801474) );
    v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:"));
    uuid = v15->_uuid;
    v15->_uuid = v17;
    objc_release(uuid);
    -[DLWTestStream setURL:](v15, "setURL:", v13);
    -[DLWTestStream setServer:](v15, "setServer:", v12);
    -[DLWTestStream setTimeout:](v15, "setTimeout:", 0.0);
    -[DLWTestStream setLastActive:](v15, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWBaseStream setQueue:](v15, "setQueue:", v11);
    v19 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v15,
            v11,
            v11);
    -[DLWBaseStream setRemote:](v15, "setRemote:", v19);
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:group:delegate:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:group:delegate:",
              v12,
              0,
              v15));
    -[DLWBaseStream setBackend:](v15, "setBackend:", v20);
    objc_release(v20);
    llhttp_init(&v15->parser, 2, &unk_100719908);
    v15->parser.data = v15;
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v15;
}
