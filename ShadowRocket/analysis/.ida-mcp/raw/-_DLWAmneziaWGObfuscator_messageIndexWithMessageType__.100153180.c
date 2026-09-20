// -[DLWAmneziaWGObfuscator messageIndexWithMessageType:] @ 0x100153180
signed __int64 __cdecl -[DLWAmneziaWGObfuscator messageIndexWithMessageType:](
        DLWAmneziaWGObfuscator *self,
        SEL a2,
        unsigned int a3)
{
  wireguard_type_range_s *magicHeaders; // x8
  unsigned int i; // w9
  signed __int64 result; // x0

  magicHeaders = self->magicHeaders;
  for ( i = 3; ; --i )
  {
    result = i;
    if ( magicHeaders[i].min <= a3 && magicHeaders[i].max >= a3 )
      break;
    if ( !(_DWORD)result )
      return -1;
  }
  return result;
}
