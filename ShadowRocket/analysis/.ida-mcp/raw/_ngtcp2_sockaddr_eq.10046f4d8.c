// _ngtcp2_sockaddr_eq @ 0x10046f4d8
__int64 __fastcall ngtcp2_sockaddr_eq(__int64 a1, __int64 a2)
{
  int v2; // w8
  __int64 v5; // x0

  v2 = *(unsigned __int8 *)(a1 + 1);
  if ( v2 != *(unsigned __int8 *)(a2 + 1) )
    return 0;
  if ( v2 == 30 )
  {
    if ( *(unsigned __int16 *)(a1 + 2) == *(unsigned __int16 *)(a2 + 2) )
      return *(_QWORD *)(a1 + 8) == *(_QWORD *)(a2 + 8) && *(_QWORD *)(a1 + 16) == *(_QWORD *)(a2 + 16);
    return 0;
  }
  if ( v2 != 2 )
  {
    v5 = ngtcp2_unreachable_fail("ngtcp2_addr.c", 74, "ngtcp2_sockaddr_eq");
    return ngtcp2_addr_eq(v5);
  }
  if ( *(unsigned __int16 *)(a1 + 2) != *(unsigned __int16 *)(a2 + 2) )
    return 0;
  return *(_DWORD *)(a1 + 4) == *(_DWORD *)(a2 + 4);
}
