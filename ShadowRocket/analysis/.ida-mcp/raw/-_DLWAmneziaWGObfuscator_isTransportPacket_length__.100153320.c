// -[DLWAmneziaWGObfuscator isTransportPacket:length:] @ 0x100153320
bool __cdecl -[DLWAmneziaWGObfuscator isTransportPacket:length:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  wireguard_type_range_s v5; // x9

  if ( a4 < 4 )
    return 0;
  v5 = self->magicHeaders[3];
  return *(_DWORD *)a3 >= v5.min && *(_DWORD *)a3 <= v5.max;
}
