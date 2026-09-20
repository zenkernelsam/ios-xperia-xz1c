// _ngtcp2_get_uint16be @ 0x100486470
unsigned __int16 *__fastcall ngtcp2_get_uint16be(_WORD *a1, unsigned __int16 *a2)
{
  *a1 = bswap32(*a2) >> 16;
  return a2 + 1;
}
