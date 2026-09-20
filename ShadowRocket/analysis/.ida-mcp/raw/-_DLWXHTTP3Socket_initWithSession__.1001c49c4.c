// -[DLWXHTTP3Socket initWithSession:] @ 0x1001c49c4 size=0xec
DLWXHTTP3Socket *__cdecl -[DLWXHTTP3Socket initWithSession:](DLWXHTTP3Socket *self, SEL a2, id a3)
{
  DLWXHTTP3Socket *v3; // x0
  __int64 v4; // x1
  DLWXHTTP3Socket *v5; // x19
  __int64 v6; // x0
  NSMutableDictionary *map; // x8
  GCDAsyncSocketPreBuffer *v8; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  __int64 v10; // x1
  __int64 v11; // x0
  NSMutableArray *writeQueue; // x8
  __int64 v13; // x1
  __int64 v14; // x0
  NSMutableArray *ackQueue; // x8
  objc_super v17; // [xsp+0h] [xbp-20h] BYREF

  v17.receiver = self;
  v17.super_class = (Class)&OBJC_CLASS___DLWXHTTP3Socket;
  v3 = -[DLWXHTTPSocket initWithSession:](&v17, "initWithSession:", a3);
  v5 = v3;
  if ( v3 )
  {
    v3->_quicVersion = 1;
    v6 = objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v4);
    map = v5->_map;
    v5->_map = (NSMutableDictionary *)v6;
    objc_release(map);
    v8 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
           objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
           "initWithCapacity:",
           1500);
    readBuffer = v5->readBuffer;
    v5->readBuffer = v8;
    objc_release(readBuffer);
    v11 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v10);
    writeQueue = v5->writeQueue;
    v5->writeQueue = (NSMutableArray *)v11;
    objc_release(writeQueue);
    v14 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v13);
    ackQueue = v5->ackQueue;
    v5->ackQueue = (NSMutableArray *)v14;
    objc_release(ackQueue);
  }
  return v5;
}