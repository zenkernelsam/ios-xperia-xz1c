// _memp_malloc @ 0x10043fae8
_QWORD *__fastcall memp_malloc(unsigned int a1)
{
  _QWORD **v1; // x8
  _QWORD *result; // x0

  if ( a1 > 7 )
    return 0;
  v1 = (_QWORD **)*((_QWORD *)*(&memp_pools + a1) + 2);
  result = *v1;
  if ( *v1 )
    *v1 = (_QWORD *)*result;
  return result;
}
