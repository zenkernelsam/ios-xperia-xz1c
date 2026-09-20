// _nghttp2_buf_reset @ 0x100453138
__int64 *__fastcall nghttp2_buf_reset(__int64 *result)
{
  __int64 v1; // x8

  v1 = *result;
  result[3] = *result;
  result[4] = v1;
  result[2] = v1;
  return result;
}
