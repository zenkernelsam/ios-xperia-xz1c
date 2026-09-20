// _ngtcp2_rtb_lost_pkt_ts @ 0x100496430
__int64 __fastcall ngtcp2_rtb_lost_pkt_ts(__int64 a1)
{
  __int64 v2; // x1
  __int64 v3; // x8
  _QWORD *v5; // [xsp+0h] [xbp-20h] BYREF
  __int64 v6; // [xsp+8h] [xbp-18h]

  if ( ngtcp2_ksl_len(a1 + 16)
    && (v5 = ngtcp2_ksl_end(a1 + 16),
        v6 = v2,
        ngtcp2_ksl_it_prev(&v5, v2),
        v3 = v5[v6 + 2],
        (*(_WORD *)(v3 + 112) & 0x10) != 0) )
  {
    return *(_QWORD *)(v3 + 40);
  }
  else
  {
    return -1;
  }
}
