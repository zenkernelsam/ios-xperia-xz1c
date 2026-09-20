// _nghttp3_opl_pop @ 0x100466bd8
_QWORD *__fastcall nghttp3_opl_pop(_QWORD **a1)
{
  _QWORD *result; // x0

  result = *a1;
  if ( result )
    *a1 = (_QWORD *)*result;
  return result;
}
