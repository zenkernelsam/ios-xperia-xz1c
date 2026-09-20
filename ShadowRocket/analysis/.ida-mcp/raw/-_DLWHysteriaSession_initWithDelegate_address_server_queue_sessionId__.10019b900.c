// -[DLWHysteriaSession initWithDelegate:address:server:queue:sessionId:] @ 0x10019b900 size=0x154
DLWHysteriaSession *__cdecl -[DLWHysteriaSession initWithDelegate:address:server:queue:sessionId:](
        DLWHysteriaSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  DLWHysteriaSession *v7; // x0
  DLWHysteriaSession *v8; // x19
  __int64 v9; // x1
  void *v10; // x20
  __int64 v11; // x1
  void *v12; // x20
  __int64 v13; // x1
  __int64 v14; // x0
  NSMutableArray *writeQueue; // x8
  __int64 v16; // x1
  __int64 v17; // x0
  NSMutableArray *ackQueue; // x8
  __int64 v19; // x1
  __int64 v20; // x0
  NSMutableIndexSet *deferredCloseStreamIds; // x8
  GCDAsyncSocketPreBuffer *v22; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  objc_super v25; // [xsp+0h] [xbp-30h] BYREF

  v25.receiver = self;
  v25.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
  v7 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
         &v25,
         "initWithDelegate:address:server:queue:sessionId:",
         a3,
         a4,
         a5,
         a6,
         a7);
  v8 = v7;
  if ( v7 )
  {
    v7->h3conn = 0;
    v7->conn = 0;
    -[DLWHysteriaSession setQuicVersion:](v7, "setQuicVersion:", 1);
    v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v9);
    -[DLWHysteriaSession setMap:](v8, "setMap:", v10);
    objc_release(v10);
    v12 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v11);
    -[DLWHysteriaSession setSmap:](v8, "setSmap:", v12);
    objc_release(v12);
    v14 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v13);
    writeQueue = v8->writeQueue;
    v8->writeQueue = (NSMutableArray *)v14;
    objc_release(writeQueue);
    v17 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v16);
    ackQueue = v8->ackQueue;
    v8->ackQueue = (NSMutableArray *)v17;
    objc_release(ackQueue);
    v20 = objc_opt_new(&OBJC_CLASS___NSMutableIndexSet, v19);
    deferredCloseStreamIds = v8->deferredCloseStreamIds;
    v8->deferredCloseStreamIds = (NSMutableIndexSet *)v20;
    objc_release(deferredCloseStreamIds);
    v22 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            0xFFFF);
    readBuffer = v8->readBuffer;
    v8->readBuffer = v22;
    objc_release(readBuffer);
    -[DLWHysteriaSession setup](v8, "setup");
  }
  return v8;
}