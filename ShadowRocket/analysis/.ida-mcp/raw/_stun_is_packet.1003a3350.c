// _stun_is_packet @ 0x1003a3350
bool __fastcall stun_is_packet(unsigned __int8 *a1, unsigned __int64 a2)
{
  return a2 >= 0x14 && bswap32(*((_DWORD *)a1 + 1)) == 554869826 && *a1 < 0x40u;
}
