// _ngtcp2_ksl_int64_greater_search @ 0x10048a094
__int64 __fastcall ngtcp2_ksl_int64_greater_search(__int64 a1, __int64 a2, _QWORD *a3)
{
  __int64 v3; // x9
  __int64 result; // x0
  _QWORD *v6; // x10

  v3 = *(unsigned int *)(a2 + 280);
  if ( !(_DWORD)v3 )
    return 0;
  result = 0;
  v6 = *(_QWORD **)(a2 + 272);
  while ( *v6 > *a3 )
  {
    ++result;
    v6 = (_QWORD *)((char *)v6 + *(_QWORD *)(a1 + 120));
    if ( v3 == result )
      return *(unsigned int *)(a2 + 280);
  }
  return result;
}
