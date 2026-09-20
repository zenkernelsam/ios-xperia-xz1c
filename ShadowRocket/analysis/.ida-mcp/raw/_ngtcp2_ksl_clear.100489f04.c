// _ngtcp2_ksl_clear @ 0x100489f04
_QWORD *__fastcall ngtcp2_ksl_clear(_QWORD *result)
{
  if ( result[8] )
  {
    result[13] = 0;
    result[9] = 0;
    result[10] = 0;
    result[8] = 0;
    return (_QWORD *)ngtcp2_objalloc_clear();
  }
  return result;
}
