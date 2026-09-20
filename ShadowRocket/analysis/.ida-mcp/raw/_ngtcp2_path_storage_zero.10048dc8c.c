// _ngtcp2_path_storage_zero @ 0x10048dc8c
__int64 __fastcall ngtcp2_path_storage_zero(__int64 a1)
{
  __int64 result; // x0

  ngtcp2_addr_init(a1, a1 + 40, 0);
  result = ngtcp2_addr_init(a1 + 16, a1 + 68, 0);
  *(_QWORD *)(a1 + 32) = 0;
  return result;
}
