// _ngtcp2_opl_pop @ 0x10048db5c
_QWORD *__fastcall ngtcp2_opl_pop(_QWORD **a1)
{
  _QWORD *result; // x0

  result = *a1;
  if ( result )
    *a1 = (_QWORD *)*result;
  return result;
}
