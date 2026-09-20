// _nghttp2_extpri_from_uint8 @ 0x100453648
int *__fastcall nghttp2_extpri_from_uint8(int *result, unsigned int a2)
{
  *result = a2 & 0x7F;
  result[1] = a2 >> 7;
  return result;
}
