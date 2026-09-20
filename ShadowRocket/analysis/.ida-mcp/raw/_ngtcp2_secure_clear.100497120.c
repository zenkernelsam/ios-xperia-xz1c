// _ngtcp2_secure_clear @ 0x100497120
__int64 __fastcall ngtcp2_secure_clear(void *a1, rsize_t __n)
{
  return memset_s(a1, __n, 0, __n);
}
