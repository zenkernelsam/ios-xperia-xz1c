// -[DLWDispatchUDPSocket initWithDelegate:queue:] @ 0x100021718 size=0xa0
DLWDispatchUDPSocket *__cdecl -[DLWDispatchUDPSocket initWithDelegate:queue:](
        DLWDispatchUDPSocket *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  DLWDispatchUDPSocket *v8; // x0
  DLWDispatchUDPSocket *v9; // x21
  objc_super v11; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWDispatchUDPSocket;
  v8 = -[DLWDispatchUDPSocket init](&v11, "init");
  v9 = v8;
  if ( v8 )
  {
    v8->socketFD = -1;
    -[DLWDispatchUDPSocket setDelegate:](v8, "setDelegate:", v6);
    -[DLWDispatchUDPSocket setQueue:](v9, "setQueue:", v7);
  }
  objc_release(v7);
  objc_release(v6);
  return v9;
}