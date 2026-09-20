// -[DLWTUICSession hopSocket] @ 0x100097ff8 size=0x108
void __cdecl -[DLWTUICSession hopSocket](DLWTUICSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x20
  DLWDispatchUDPSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  DLWDispatchUDPSocket *v6; // x20
  DLWDispatchUDPSocket *v7; // x20
  DLWDispatchUDPSocket *v8; // x0
  DLWDispatchUDPSocket *v9; // x20
  id v10; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
  -[DLWTUICSession setPreSocket:](self, "setPreSocket:", v3);
  objc_release(v3);
  v4 = objc_alloc(&OBJC_CLASS___DLWDispatchUDPSocket);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v6 = -[DLWDispatchUDPSocket initWithDelegate:queue:](v4, "initWithDelegate:queue:", self, v5);
  -[DLWTUICSession setSocket:](self, "setSocket:", v6);
  objc_release(v6);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
  LODWORD(v5) = -[DLWDispatchUDPSocket createSocket](v7, "createSocket");
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTUICSession socket](self, "socket"));
  v9 = v8;
  if ( (_DWORD)v5 )
  {
    -[DLWDispatchUDPSocket setupReadWriteEvent](v8, "setupReadWriteEvent");
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket errorString](v8, "errorString"));
    -[DLWTUICSession closeWithReason:](self, "closeWithReason:", v10);
    objc_release(v10);
  }
  objc_release(v9);
}