// -[DLWAmneziaWGObfuscator updateUDPWindowWithPacketSize:] @ 0x100153350
void __cdecl -[DLWAmneziaWGObfuscator updateUDPWindowWithPacketSize:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        unsigned __int64 a3)
{
  unsigned int v3; // w8

  v3 = -1;
  if ( a3 < 0xFFFFFFFF )
    v3 = a3;
  if ( self->udpWindow < v3 )
    self->udpWindow = v3;
}
