// -[DLWL3PacketRelaySocket writePacket:host:port:isDomain:] @ 0x1000b3428 size=0xbc
void __cdecl -[DLWL3PacketRelaySocket writePacket:host:port:isDomain:](
        DLWL3PacketRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        bool a6)
{
  _BOOL4 v6; // w21
  id v9; // x19
  id v10; // x20
  DLWServer *v11; // x0
  DLWServer *v12; // x22
  id v13; // x3

  v6 = a6;
  v9 = objc_retain(a3);
  v10 = objc_retain(a4);
  if ( !-[DLWRelaySocket closed](self, "closed") )
  {
    -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWRelaySocket setTransmit:](
      self,
      "setTransmit:",
      (char *)objc_msgSend(v9, "udpPayloadLength") + -[DLWRelaySocket transmit](self, "transmit"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    v12 = v11;
    if ( v6 )
      v13 = v10;
    else
      v13 = 0;
    -[DLWServer forwardUdpPacket:domain:](v11, "forwardUdpPacket:domain:", v9, v13);
    objc_release(v12);
  }
  objc_release(v10);
  objc_release(v9);
}