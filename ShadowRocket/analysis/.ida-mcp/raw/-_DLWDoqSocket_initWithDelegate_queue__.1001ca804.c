// -[DLWDoqSocket initWithDelegate:queue:] @ 0x1001ca804 size=0xb4
DLWDoqSocket *__cdecl -[DLWDoqSocket initWithDelegate:queue:](DLWDoqSocket *self, SEL a2, id a3, id a4)
{
  DLWDoqSocket *v4; // x0
  DLWDoqSocket *v5; // x19
  __int64 v6; // x1
  __int64 v7; // x0
  NSMutableArray *pendings; // x8
  GCDAsyncSocketPreBuffer *v9; // x0
  GCDAsyncSocketPreBuffer *readBuffer; // x8
  objc_super v12; // [xsp+0h] [xbp-20h] BYREF

  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWDoqSocket;
  v4 = -[DLWDNSBaseSocket initWithDelegate:queue:](&v12, "initWithDelegate:queue:", a3, a4);
  v5 = v4;
  if ( v4 )
  {
    -[DLWDoqSocket setQuicVersion:](v4, "setQuicVersion:", 1);
    v7 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
    pendings = v5->pendings;
    v5->pendings = (NSMutableArray *)v7;
    objc_release(pendings);
    v5->socketFD = -1;
    v9 = -[GCDAsyncSocketPreBuffer initWithCapacity:](
           objc_alloc(&OBJC_CLASS___GCDAsyncSocketPreBuffer),
           "initWithCapacity:",
           1500);
    readBuffer = v5->readBuffer;
    v5->readBuffer = v9;
    objc_release(readBuffer);
  }
  return v5;
}