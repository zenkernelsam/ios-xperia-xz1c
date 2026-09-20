// _ngtcp2_acktr_increase_ecn_counts @ 0x10046f45c
__int64 __fastcall ngtcp2_acktr_increase_ecn_counts(__int64 result, _BYTE *a2)
{
  __int64 v2; // x8

  if ( (*a2 & 3u) > 1 )
  {
    v2 = 744;
    if ( (*a2 & 3) == 2 )
      v2 = 728;
  }
  else
  {
    if ( (*a2 & 3) == 0 )
      return result;
    v2 = 736;
  }
  ++*(_QWORD *)(result + v2);
  return result;
}
