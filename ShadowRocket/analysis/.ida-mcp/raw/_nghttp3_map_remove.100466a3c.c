// _nghttp3_map_remove @ 0x100466a3c
__int64 __fastcall nghttp3_map_remove(_QWORD *a1, __int64 a2)
{
  __int64 v2; // x8
  unsigned __int64 v3; // x9
  __int64 v4; // x10
  __int64 v5; // x11
  __int64 v6; // x8
  __int64 v7; // x8
  __int64 v9; // x12
  unsigned int v10; // w11
  unsigned __int64 v11; // x10
  __int64 v12; // x13
  __int64 v13; // x15

  if ( !a1[5] )
    return 4294967195LL;
  v2 = a1[6];
  v3 = (0x9C7EAAC866455929LL * (a1[4] + a2)) >> -(char)v2;
  v4 = a1[2];
  if ( !*(_BYTE *)(v4 + v3) )
    return 4294967195LL;
  v5 = 0;
  v6 = ~(-1LL << v2);
  while ( *(_QWORD *)(*a1 + 8 * v3) != a2 )
  {
    v3 = (v3 + 1) & v6;
    if ( ++v5 >= (unsigned __int64)*(unsigned __int8 *)(v4 + v3) )
      return 4294967195LL;
  }
  v9 = (v3 + 1) & v6;
  while ( 1 )
  {
    v10 = *(unsigned __int8 *)(v4 + v9);
    if ( v10 < 2 )
      break;
    v11 = v3;
    v3 = v9;
    v12 = a1[1];
    v13 = *(_QWORD *)(v12 + 8 * v9);
    *(_QWORD *)(*a1 + 8 * v11) = *(_QWORD *)(*a1 + 8 * v9);
    *(_QWORD *)(v12 + 8 * v11) = v13;
    *(_BYTE *)(a1[2] + v11) = v10 - 1;
    v9 = (v9 + 1) & v6;
    v4 = a1[2];
  }
  v7 = 0;
  *(_BYTE *)(v4 + v3) = 0;
  --a1[5];
  return v7;
}
