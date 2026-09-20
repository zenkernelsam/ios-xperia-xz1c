// _ngtcp2_path_storage_init2 @ 0x10048dc70
void **__fastcall ngtcp2_path_storage_init2(__int64 a1, __int64 a2)
{
  return ngtcp2_path_storage_init(
           a1,
           *(const void **)a2,
           *(unsigned int *)(a2 + 8),
           *(const void **)(a2 + 16),
           *(unsigned int *)(a2 + 24),
           *(_QWORD *)(a2 + 32));
}
