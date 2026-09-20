// _ngtcp2_path_storage_init @ 0x10048dbf0
void **__fastcall ngtcp2_path_storage_init(
        __int64 a1,
        const void *a2,
        size_t a3,
        const void *a4,
        size_t a5,
        __int64 a6)
{
  void **result; // x0

  ngtcp2_addr_init(a1, a1 + 40, 0);
  ngtcp2_addr_init(a1 + 16, a1 + 68, 0);
  ngtcp2_addr_copy_byte((void **)a1, a2, a3);
  result = ngtcp2_addr_copy_byte((void **)(a1 + 16), a4, a5);
  *(_QWORD *)(a1 + 32) = a6;
  return result;
}
