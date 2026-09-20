// _ngtcp2_ksl_it_prev @ 0x100489f44
_QWORD *__fastcall ngtcp2_ksl_it_prev(_QWORD *result, __int64 a2)
{
  __int64 v2; // x8
  __int64 v3; // x8
  __int64 v4; // x8

  v2 = result[1];
  if ( v2 )
  {
    v3 = v2 - 1;
  }
  else
  {
    v4 = *(_QWORD *)(*result + 8LL);
    if ( !v4 )
      sub_10052AA58(result, a2);
    *result = v4;
    v3 = (unsigned int)(*(_DWORD *)(v4 + 280) - 1);
  }
  result[1] = v3;
  return result;
}
