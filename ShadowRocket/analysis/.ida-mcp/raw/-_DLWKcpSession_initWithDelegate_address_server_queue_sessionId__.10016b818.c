// -[DLWKcpSession initWithDelegate:address:server:queue:sessionId:] @ 0x10016b818 size=0x1cc
DLWKcpSession *__cdecl -[DLWKcpSession initWithDelegate:address:server:queue:sessionId:](
        DLWKcpSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  id v15; // x22
  id v16; // x23
  DLWKcpSession *v17; // x0
  DLWKcpSession *v18; // x24
  GCDAsyncSocketPreBuffer *v19; // x0
  GCDAsyncSocketPreBuffer *preBuffer; // x8
  GCDAsyncSocketPreBuffer *v21; // x0
  GCDAsyncSocketPreBuffer *kcpBuffer; // x8
  __int64 v23; // x1
  __int64 v24; // x0
  NSMutableArray *writeQueue; // x8
  __int64 v26; // x1
  __int64 v27; // x0
  GCDLinkedListQueue *pendingPackets; // x8
  objc_super v30; // [xsp+0h] [xbp-50h] BYREF

  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a5);
  v15 = objc_retain(a6);
  v16 = objc_retain(a7);
  v30.receiver = self;
  v30.super_class = (Class)&OBJC_CLASS___DLWKcpSession;
  v17 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v30,
          "initWithDelegate:address:server:queue:sessionId:",
          v12,
          v13,
          v14,
          v15,
          v16);
  v18 = v17;
  if ( v17 )
  {
    v17->socketFD = -1;
    v19 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            4096);
    preBuffer = v18->preBuffer;
    v18->preBuffer = v19;
    objc_release(preBuffer);
    v21 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            4096);
    kcpBuffer = v18->kcpBuffer;
    v18->kcpBuffer = v21;
    objc_release(kcpBuffer);
    v24 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v23);
    writeQueue = v18->writeQueue;
    v18->writeQueue = (NSMutableArray *)v24;
    objc_release(writeQueue);
    v27 = objc_opt_new(&OBJC_CLASS___GCDLinkedListQueue, v26);
    pendingPackets = v18->pendingPackets;
    v18->pendingPackets = (GCDLinkedListQueue *)v27;
    objc_release(pendingPackets);
    -[DLWKcpSession setupKcp](v18, "setupKcp");
    -[DLWKcpSession connect](v18, "connect");
  }
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v18;
}