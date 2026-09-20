// _ngtcp2_path_copy @ 0x10048db7c
void **__fastcall ngtcp2_path_copy(__int64 a1, __int64 a2)
{
  void **result; // x0

  ngtcp2_addr_copy((void **)a1, a2);
  result = ngtcp2_addr_copy((void **)(a1 + 16), a2 + 16);
  *(_QWORD *)(a1 + 32) = *(_QWORD *)(a2 + 32);
  return result;
}
