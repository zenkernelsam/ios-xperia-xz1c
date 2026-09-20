// _ngtcp2_dcidtr_track_retired_seq @ 0x1004869f0
__int64 __fastcall ngtcp2_dcidtr_track_retired_seq(__int64 a1, __int64 a2)
{
  unsigned __int64 v2; // x9

  v2 = *(_QWORD *)(a1 + 3072);
  if ( v2 > 0xF )
    return 4294967086LL;
  *(_QWORD *)(a1 + 3072) = v2 + 1;
  *(_QWORD *)(a1 + 8 * v2 + 2944) = a2;
  return 0;
}
