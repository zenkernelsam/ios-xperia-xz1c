// _nghttp2_map_free @ 0x1004581b0
_QWORD *__fastcall nghttp2_map_free(_QWORD *result)
{
  if ( result )
    return (_QWORD *)nghttp2_mem_free(result[3], *result);
  return result;
}
