// -[DLWMkcpReceivingWindow initWithConnection:] @ 0x10044febc
DLWMkcpReceivingWindow *__cdecl -[DLWMkcpReceivingWindow initWithConnection:](
        DLWMkcpReceivingWindow *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  DLWMkcpReceivingWindow *v5; // x0
  DLWMkcpReceivingWindow *v6; // x20
  NSMutableDictionary *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWMkcpReceivingWindow;
  v5 = -[DLWMkcpReceivingWindow init](&v9, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWMkcpReceivingWindow setConn:](v5, "setConn:", v4);
    v7 = +[NSMutableDictionary new](&OBJC_CLASS___NSMutableDictionary, "new");
    -[DLWMkcpReceivingWindow setCache:](v6, "setCache:", v7);
    objc_release(v7);
  }
  objc_release(v4);
  return v6;
}
