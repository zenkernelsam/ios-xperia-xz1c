// -[DLWHTTP3Session initWithDelegate:address:server:queue:sessionId:] @ 0x100055130 size=0xd0
DLWHTTP3Session *__cdecl -[DLWHTTP3Session initWithDelegate:address:server:queue:sessionId:](
        DLWHTTP3Session *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  DLWHTTP3Session *v7; // x0
  __int64 v8; // x1
  DLWHTTP3Session *v9; // x19
  __int64 v10; // x0
  NSMutableArray *writeQueue; // x8
  __int64 v12; // x1
  __int64 v13; // x0
  NSMutableArray *ackQueue; // x8
  GCDAsyncSocketPreBuffer *v15; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  objc_super v18; // [xsp+0h] [xbp-20h] BYREF

  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWHTTP3Session;
  v7 = -[DLWHTTPSession initWithDelegate:address:server:queue:sessionId:](
         &v18,
         "initWithDelegate:address:server:queue:sessionId:",
         a3,
         a4,
         a5,
         a6,
         a7);
  v9 = v7;
  if ( v7 )
  {
    v7->_quicVersion = 1;
    v10 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v8);
    writeQueue = v9->writeQueue;
    v9->writeQueue = (NSMutableArray *)v10;
    objc_release(writeQueue);
    v13 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v12);
    ackQueue = v9->ackQueue;
    v9->ackQueue = (NSMutableArray *)v13;
    objc_release(ackQueue);
    v15 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
            objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
            "initWithCapacity:",
            1500);
    readBuffer = v9->readBuffer;
    v9->readBuffer = v15;
    objc_release(readBuffer);
    -[DLWHTTP3Session start](v9, "start");
  }
  return v9;
}