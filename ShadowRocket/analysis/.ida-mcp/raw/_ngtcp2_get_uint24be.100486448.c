// _ngtcp2_get_uint24be @ 0x100486448
__int64 __fastcall ngtcp2_get_uint24be(__int64 a1, __int16 *a2)
{
  __int16 v2; // w8

  *(_DWORD *)a1 = 0;
  v2 = *a2;
  *(_BYTE *)(a1 + 3) = *((_BYTE *)a2 + 2);
  *(_WORD *)(a1 + 1) = v2;
  *(_DWORD *)a1 = bswap32(*(_DWORD *)a1);
  return (__int64)a2 + 3;
}
