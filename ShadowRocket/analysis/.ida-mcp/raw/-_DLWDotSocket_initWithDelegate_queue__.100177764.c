// -[DLWDotSocket initWithDelegate:queue:] @ 0x100177764 size=0xcc
DLWDotSocket *__cdecl -[DLWDotSocket initWithDelegate:queue:](DLWDotSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  __int64 v7; // x1
  DLWDotSocket *v8; // x20
  void *v9; // x21
  DLWChainSocket *v10; // x21
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a4);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWDotSocket;
  v8 = -[DLWDNSBaseSocket initWithDelegate:queue:](&v12, "initWithDelegate:queue:", a3, v6);
  if ( v8 )
  {
    v9 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
    -[DLWDotSocket setPackets:](v8, "setPackets:", v9);
    objc_release(v9);
    v10 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v8,
            v6,
            v6);
    -[DLWDobSocket setSocket:](v8, "setSocket:", v10);
    objc_release(v10);
  }
  objc_release(v6);
  return v8;
}