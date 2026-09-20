// _nghttp3_buf_reset @ 0x100460e20
__int64 *__fastcall nghttp3_buf_reset(__int64 *result)
{
  __int64 v1; // x8

  v1 = *result;
  result[2] = *result;
  result[3] = v1;
  return result;
}
