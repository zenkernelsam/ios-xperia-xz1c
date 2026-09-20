// -[DLWMkcpConfig sendingInFlightSize] @ 0x10044baec
unsigned int __cdecl -[DLWMkcpConfig sendingInFlightSize](DLWMkcpConfig *self, SEL a2)
{
  unsigned int v3; // w20
  unsigned int v4; // w20
  unsigned int v5; // w8

  v3 = -[DLWMkcpConfig uplinkCapacity](self, "uplinkCapacity") << 20;
  v4 = v3 / -[DLWMkcpConfig mtu](self, "mtu");
  v5 = v4 / (0x3E8 / -[DLWMkcpConfig tti](self, "tti"));
  if ( v5 <= 8 )
    return 8;
  else
    return v5;
}
