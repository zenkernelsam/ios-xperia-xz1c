// -[DLWUdpTunnel activeTimeout] @ 0x1001b9c24 size=0x30
double __cdecl -[DLWUdpTunnel activeTimeout](DLWUdpTunnel *self, SEL a2)
{
  double v2; // d0
  double v3; // d2

  -[DLWUdpTunnel timeout](self, "timeout");
  v3 = 3.0;
  if ( v2 >= 3.0 )
    v3 = v2;
  if ( v2 == 0.0 )
    return 300.0;
  else
    return v3;
}