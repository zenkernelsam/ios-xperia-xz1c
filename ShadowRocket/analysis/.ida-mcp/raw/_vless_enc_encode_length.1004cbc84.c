// _vless_enc_encode_length @ 0x1004cbc84
_WORD *__fastcall vless_enc_encode_length(_WORD *result, unsigned int a2)
{
  *result = bswap32(a2) >> 16;
  return result;
}
