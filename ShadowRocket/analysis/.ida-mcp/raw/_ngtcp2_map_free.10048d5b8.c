// _ngtcp2_map_free @ 0x10048d5b8
_QWORD *__fastcall ngtcp2_map_free(_QWORD *result)
{
  if ( result )
    return (_QWORD *)ngtcp2_mem_free(result[3], *result);
  return result;
}
