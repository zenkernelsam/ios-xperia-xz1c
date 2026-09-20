// -[DLWMkcpSendingWindow initWithWithWorker:onPacketLoss:] @ 0x1004518f0
DLWMkcpSendingWindow *__cdecl -[DLWMkcpSendingWindow initWithWithWorker:onPacketLoss:](
        DLWMkcpSendingWindow *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  DLWMkcpSendingWindow *v8; // x21
  NSMutableArray *v9; // x22
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWMkcpSendingWindow;
  v8 = -[DLWMkcpSendingWindow init](&v11, "init");
  if ( v8 )
  {
    v9 = +[NSMutableArray new](&OBJC_CLASS___NSMutableArray, "new");
    -[DLWMkcpSendingWindow setCache:](v8, "setCache:", v9);
    objc_release(v9);
    -[DLWMkcpSendingWindow setWorker:](v8, "setWorker:", v6);
    -[DLWMkcpSendingWindow setOnPacketLoss:](v8, "setOnPacketLoss:", v7);
  }
  objc_release(v7);
  objc_release(v6);
  return v8;
}
