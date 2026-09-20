// -[DLWIcmpTunnel doReceiveEOFWithSocketFD:] @ 0x100047044 size=0x6c
void __cdecl -[DLWIcmpTunnel doReceiveEOFWithSocketFD:](DLWIcmpTunnel *self, SEL a2, int a3)
{
  if ( -[DLWIcmpTunnel socketFD](self, "socketFD") == a3 )
  {
    -[DLWIcmpTunnel close](self, "close");
    -[DLWIcmpTunnel setup](self, "setup");
  }
  else if ( -[DLWIcmpTunnel socketFD6](self, "socketFD6") == a3 )
  {
    -[DLWIcmpTunnel close6](self, "close6");
    -[DLWIcmpTunnel setup6](self, "setup6");
  }
}