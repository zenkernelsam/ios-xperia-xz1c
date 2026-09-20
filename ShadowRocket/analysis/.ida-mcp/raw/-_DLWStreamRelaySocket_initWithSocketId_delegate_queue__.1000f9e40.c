// -[DLWStreamRelaySocket initWithSocketId:delegate:queue:] @ 0x1000f9e40
DLWStreamRelaySocket *__cdecl -[DLWStreamRelaySocket initWithSocketId:delegate:queue:](
        DLWStreamRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  DLWStreamRelaySocket *v5; // x0
  DLWStreamRelaySocket *v6; // x19
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWStreamRelaySocket;
  v5 = -[DLWRelaySocket initWithSocketId:delegate:queue:](&v8, "initWithSocketId:delegate:queue:", a3, a4, a5);
  v6 = v5;
  if ( v5 )
    -[DLWStreamRelaySocket setupStreamRelaySocket](v5, "setupStreamRelaySocket");
  return v6;
}
