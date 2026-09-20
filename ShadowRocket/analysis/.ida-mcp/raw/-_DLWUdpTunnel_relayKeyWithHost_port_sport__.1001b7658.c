// -[DLWUdpTunnel relayKeyWithHost:port:sport:] @ 0x1001b7658 size=0x34
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWUdpTunnel relayKeyWithHost:port:sport:](
        DLWUdpTunnel *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned __int16 a5)
{
  return +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu:%hu"), a3, a4, a5);
}