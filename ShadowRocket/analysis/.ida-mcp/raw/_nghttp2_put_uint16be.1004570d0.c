// _nghttp2_put_uint16be @ 0x1004570d0
_WORD *__fastcall nghttp2_put_uint16be(_WORD *result, unsigned int a2)
{
  *result = __rev16(a2);
  return result;
}
