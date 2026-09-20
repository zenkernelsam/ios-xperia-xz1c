// _nghttp3_ksl_range_exclusive_search @ 0x10046651c
__int64 __fastcall nghttp3_ksl_range_exclusive_search(__int64 a1, __int64 a2, unsigned __int64 *a3)
{
  __int64 v3; // x9
  __int64 result; // x0
  unsigned __int64 *v6; // x10
  unsigned __int64 v7; // x11
  unsigned __int64 v8; // x12

  v3 = *(unsigned int *)(a2 + 280);
  if ( !(_DWORD)v3 )
    return 0;
  result = 0;
  v6 = *(unsigned __int64 **)(a2 + 272);
  v7 = *a3;
  while ( *v6 < v7 )
  {
    v8 = v6[1];
    if ( v8 >= a3[1] )
      v8 = a3[1];
    if ( v7 < v8 )
      break;
    ++result;
    v6 = (unsigned __int64 *)((char *)v6 + *(_QWORD *)(a1 + 120));
    if ( v3 == result )
      return *(unsigned int *)(a2 + 280);
  }
  return result;
}
