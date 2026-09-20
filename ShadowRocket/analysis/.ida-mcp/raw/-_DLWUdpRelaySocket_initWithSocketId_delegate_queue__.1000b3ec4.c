// -[DLWUdpRelaySocket initWithSocketId:delegate:queue:] @ 0x1000b3ec4
DLWUdpRelaySocket *__cdecl -[DLWUdpRelaySocket initWithSocketId:delegate:queue:](
        DLWUdpRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  DLWUdpRelaySocket *v10; // x21
  DLWUdpSocket *v11; // x22
  objc_super v13; // [xsp+0h] [xbp-30h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  v13.receiver = self;
  v13.super_class = (Class)&OBJC_CLASS___DLWUdpRelaySocket;
  v10 = -[DLWRelaySocket initWithSocketId:delegate:queue:](&v13, "initWithSocketId:delegate:queue:", v8, a4, v9);
  if ( v10 )
  {
    v11 = -[DLWUdpSocket initWithSocketId:delegate:queue:](
            objc_alloc(&OBJC_CLASS___DLWUdpSocket),
            "initWithSocketId:delegate:queue:",
            v8,
            v10,
            v9);
    -[DLWUdpRelaySocket setSocket:](v10, "setSocket:", v11);
    objc_release(v11);
  }
  objc_release(v9);
  objc_release(v8);
  return v10;
}
