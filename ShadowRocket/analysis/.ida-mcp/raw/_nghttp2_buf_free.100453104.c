// _nghttp2_buf_free @ 0x100453104
_QWORD *__fastcall nghttp2_buf_free(_QWORD *result, __int64 a2)
{
  _QWORD *v2; // x19

  if ( result )
  {
    v2 = result;
    result = (_QWORD *)nghttp2_mem_free(a2, *result);
    *v2 = 0;
  }
  return result;
}
