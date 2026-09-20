// -[NEPacketTunnelNetworkSettings subnetMaskWithLength:] @ 0x1001da838 size=0x58
id __cdecl -[NEPacketTunnelNetworkSettings subnetMaskWithLength:](
        NEPacketTunnelNetworkSettings *self,
        SEL a2,
        unsigned __int8 a3)
{
  unsigned int v3; // w8

  v3 = -1 << -a3;
  if ( !a3 )
    v3 = 0;
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%u.%u.%u.%u"),
           HIBYTE(v3),
           BYTE2(v3),
           BYTE1(v3),
           (unsigned __int8)v3);
}