// _MMDB_strerror @ 0x10024348c
const char *__fastcall MMDB_strerror(unsigned int a1)
{
  if ( a1 > 0xB )
    return "Unknown error code";
  else
    return off_10071ECE8[a1];
}
