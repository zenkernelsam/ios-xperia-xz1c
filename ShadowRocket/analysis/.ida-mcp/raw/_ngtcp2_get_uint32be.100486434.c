// _ngtcp2_get_uint32be @ 0x100486434
unsigned int *__fastcall ngtcp2_get_uint32be(_DWORD *a1, unsigned int *a2)
{
  *a1 = bswap32(*a2);
  return a2 + 1;
}
