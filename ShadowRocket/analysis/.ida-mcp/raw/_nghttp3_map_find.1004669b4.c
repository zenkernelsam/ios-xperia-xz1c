// _nghttp3_map_find @ 0x1004669b4
__int64 __fastcall nghttp3_map_find(_QWORD *a1, __int64 a2)
{
  __int64 v2; // x11
  unsigned __int64 v3; // x8
  __int64 v4; // x9
  __int64 v5; // x10
  __int64 v6; // x11

  if ( !a1[5] )
    return 0;
  v2 = a1[6];
  v3 = (0x9C7EAAC866455929LL * (a1[4] + a2)) >> -(char)v2;
  v4 = a1[2];
  if ( !*(_BYTE *)(v4 + v3) )
    return 0;
  v5 = 0;
  v6 = ~(-1LL << v2);
  while ( *(_QWORD *)(*a1 + 8 * v3) != a2 )
  {
    v3 = (v3 + 1) & v6;
    if ( ++v5 >= (unsigned __int64)*(unsigned __int8 *)(v4 + v3) )
      return 0;
  }
  return *(_QWORD *)(a1[1] + 8 * v3);
}
