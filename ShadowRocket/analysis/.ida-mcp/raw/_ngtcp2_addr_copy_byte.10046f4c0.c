// _ngtcp2_addr_copy_byte @ 0x10046f4c0
void **__fastcall ngtcp2_addr_copy_byte(void **result, const void *a2, size_t __n)
{
  *((_DWORD *)result + 2) = __n;
  if ( (_DWORD)__n )
    return (void **)memcpy(*result, a2, (unsigned int)__n);
  return result;
}
