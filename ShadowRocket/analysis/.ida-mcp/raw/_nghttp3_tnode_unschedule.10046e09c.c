// _nghttp3_tnode_unschedule @ 0x10046e09c
_QWORD *__fastcall nghttp3_tnode_unschedule(_QWORD *result, __int64 a2)
{
  _QWORD *v2; // x19

  if ( *result != -1 )
  {
    v2 = result;
    result = (_QWORD *)nghttp3_pq_remove(a2, result);
    *v2 = -1;
  }
  return result;
}
