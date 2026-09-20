// -[DLWUdpTunnel sendPacket:domain:port:sport:] @ 0x1001b7650 size=0x8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWUdpTunnel sendPacket:domain:port:sport:](
        DLWUdpTunnel *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        unsigned __int16 a6)
{
  -[DLWUdpTunnel sendPacket:domain:port:sport:options:](
    self,
    "sendPacket:domain:port:sport:options:",
    a3,
    a4,
    a5,
    a6,
    37);
}