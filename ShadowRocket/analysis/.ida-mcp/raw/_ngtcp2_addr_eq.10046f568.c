// _ngtcp2_addr_eq @ 0x10046f568
__int64 __fastcall ngtcp2_addr_eq(__int64 *a1, __int64 *a2)
{
  return ngtcp2_sockaddr_eq(*a1, *a2);
}
