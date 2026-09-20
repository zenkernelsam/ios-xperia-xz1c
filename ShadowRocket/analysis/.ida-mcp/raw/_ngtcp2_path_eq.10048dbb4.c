// _ngtcp2_path_eq @ 0x10048dbb4
__int64 __fastcall ngtcp2_path_eq(__int64 *a1, __int64 *a2)
{
  __int64 result; // x0

  result = ngtcp2_addr_eq(a1, a2);
  if ( (_DWORD)result )
    return (unsigned int)ngtcp2_addr_eq(a1 + 2, a2 + 2) != 0;
  return result;
}
