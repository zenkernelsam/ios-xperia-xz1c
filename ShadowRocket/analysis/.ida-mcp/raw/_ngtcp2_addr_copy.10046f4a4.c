// _ngtcp2_addr_copy @ 0x10046f4a4
void **__fastcall ngtcp2_addr_copy(void **result, __int64 a2)
{
  size_t v2; // x2

  v2 = *(unsigned int *)(a2 + 8);
  *((_DWORD *)result + 2) = v2;
  if ( (_DWORD)v2 )
    return (void **)memcpy(*result, *(const void **)a2, v2);
  return result;
}
