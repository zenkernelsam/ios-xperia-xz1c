// -[DLWRelaySocket initWithSocketId:delegate:queue:] @ 0x1000b23f8
DLWRelaySocket *__cdecl -[DLWRelaySocket initWithSocketId:delegate:queue:](
        DLWRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWRelaySocket *v11; // x0
  DLWRelaySocket *v12; // x22
  objc_super v14; // [xsp+0h] [xbp-30h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v14.receiver = self;
  v14.super_class = (Class)&OBJC_CLASS___DLWRelaySocket;
  v11 = -[DLWRelaySocket init](&v14, "init");
  v12 = v11;
  if ( v11 )
  {
    -[DLWRelaySocket setSocketId:](v11, "setSocketId:", v8);
    -[DLWRelaySocket setDelegate:](v12, "setDelegate:", v9);
    -[DLWRelaySocket setQueue:](v12, "setQueue:", v10);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  return v12;
}
