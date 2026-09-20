// _wireguard_strerror @ 0x1003ab8f0
const char *__fastcall wireguard_strerror(unsigned __int64 a1)
{
  if ( a1 > 0xE )
    return "unknown wireguard error";
  else
    return off_10072E258[a1];
}
