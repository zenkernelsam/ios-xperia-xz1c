// -[DLWL3PacketRelaySocket initWithServer:socketId:delegate:queue:] @ 0x1000b3378 size=0x84
DLWL3PacketRelaySocket *__cdecl -[DLWL3PacketRelaySocket initWithServer:socketId:delegate:queue:](
        DLWL3PacketRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  DLWL3PacketRelaySocket *v11; // x0
  DLWL3PacketRelaySocket *v12; // x20

  v10 = objc_retain(a3);
  v11 = -[DLWRelaySocket initWithSocketId:delegate:queue:](self, "initWithSocketId:delegate:queue:", a4, a5, a6);
  v12 = v11;
  if ( v11 )
  {
    -[DLWRelaySocket setServer:](v11, "setServer:", v10);
    -[DLWRelaySocket setLastActive:](v12, "setLastActive:", CFAbsoluteTimeGetCurrent());
  }
  objc_release(v10);
  return v12;
}