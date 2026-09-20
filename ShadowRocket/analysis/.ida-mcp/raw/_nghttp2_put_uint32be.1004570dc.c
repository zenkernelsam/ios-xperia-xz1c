// _nghttp2_put_uint32be @ 0x1004570dc
_DWORD *__fastcall nghttp2_put_uint32be(_DWORD *result, unsigned int a2)
{
  *result = bswap32(a2);
  return result;
}
