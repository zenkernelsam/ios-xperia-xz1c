// _ngtcp2_pkt_validate_ack @ 0x100490350
__int64 __fastcall ngtcp2_pkt_validate_ack(_QWORD *a1, __int64 a2)
{
  __int64 v2; // x8
  __int64 v3; // x9
  bool v4; // cc
  __int64 v5; // x8
  __int64 v7; // x9
  __int64 *i; // x10
  __int64 v9; // x11
  __int64 v10; // x8

  v2 = a1[1];
  v3 = a1[7];
  v4 = v2 < v3;
  v5 = v2 - v3;
  if ( v4 )
    return 4294967091LL;
  if ( v5 < a2 )
    return 4294967093LL;
  v7 = a1[8];
  if ( v7 )
  {
    for ( i = (__int64 *)(a1[9] + 8LL); ; i += 2 )
    {
      v9 = *(i - 1) + 2;
      v4 = v5 < v9;
      v10 = v5 - v9;
      if ( v4 )
        break;
      v4 = v10 < *i;
      v5 = v10 - *i;
      if ( v4 )
        break;
      if ( v5 < a2 )
        return 4294967093LL;
      if ( !--v7 )
        return 0;
    }
    return 4294967091LL;
  }
  return 0;
}
