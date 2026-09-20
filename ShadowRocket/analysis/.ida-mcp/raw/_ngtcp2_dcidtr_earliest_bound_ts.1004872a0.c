// _ngtcp2_dcidtr_earliest_bound_ts @ 0x1004872a0
__int64 __fastcall ngtcp2_dcidtr_earliest_bound_ts(__int64 a1)
{
  __int64 v1; // x22
  __int64 v3; // x21
  unsigned __int64 v4; // x19
  __int64 v5; // x0
  unsigned __int64 v6; // x8

  v1 = *(_QWORD *)(a1 + 1688);
  if ( !v1 )
    return -1;
  v3 = 0;
  v4 = -1;
  do
  {
    v5 = ngtcp2_ringbuf_get(a1 + 1648, v3);
    if ( !*(_QWORD *)(v5 + 8) )
      sub_10052A648();
    v6 = *(_QWORD *)(v5 + 144);
    if ( v6 == -1 )
      sub_10052A620();
    if ( v4 >= v6 )
      v4 = *(_QWORD *)(v5 + 144);
    ++v3;
  }
  while ( v1 != v3 );
  return v4;
}
