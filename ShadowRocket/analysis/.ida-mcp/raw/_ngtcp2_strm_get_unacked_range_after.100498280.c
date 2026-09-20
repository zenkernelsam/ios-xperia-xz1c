// _ngtcp2_strm_get_unacked_range_after @ 0x100498280
__int64 __fastcall ngtcp2_strm_get_unacked_range_after(__int64 a1, __int64 a2)
{
  __int64 v3; // x0

  v3 = *(_QWORD *)(a1 + 24);
  if ( v3 )
    return ngtcp2_gaptr_get_first_gap_after(v3, a2);
  else
    return *(_QWORD *)(a1 + 32);
}
