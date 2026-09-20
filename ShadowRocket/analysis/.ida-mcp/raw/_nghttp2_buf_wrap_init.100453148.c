// _nghttp2_buf_wrap_init @ 0x100453148
_QWORD *__fastcall nghttp2_buf_wrap_init(_QWORD *result, __int64 a2, __int64 a3)
{
  result[3] = a2;
  result[4] = a2;
  result[1] = a2;
  result[2] = a2;
  *result = a2;
  if ( a3 )
    result[1] = a2 + a3;
  return result;
}
