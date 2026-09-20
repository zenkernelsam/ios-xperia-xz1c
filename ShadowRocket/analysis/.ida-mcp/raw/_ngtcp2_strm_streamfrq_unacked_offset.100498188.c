// _ngtcp2_strm_streamfrq_unacked_offset @ 0x100498188
__int64 __fastcall ngtcp2_strm_streamfrq_unacked_offset(__int64 a1)
{
  __int64 v2; // x0
  _QWORD *v3; // x20
  __int64 v4; // x1
  __int64 v5; // x21
  __int64 v6; // x23
  __int64 v7; // x0
  unsigned __int64 first_gap_after; // x22
  __int64 v9; // x0
  unsigned __int64 v10; // x8
  unsigned __int64 v11; // x8

  v2 = *(_QWORD *)(a1 + 40);
  if ( !v2 )
    sub_10052C1F0();
  if ( !ngtcp2_ksl_len(v2) )
    sub_10052C1C8();
  v3 = ngtcp2_ksl_begin(*(_QWORD *)(a1 + 40));
  v5 = v4;
  while ( v5 != *((_DWORD *)v3 + 70) || *v3 )
  {
    v6 = v3[v5 + 2];
    v7 = *(_QWORD *)(a1 + 24);
    if ( v7 )
      first_gap_after = ngtcp2_gaptr_get_first_gap_after(v7, *(_QWORD *)(v6 + 48));
    else
      first_gap_after = *(_QWORD *)(a1 + 32);
    v9 = ngtcp2_vec_len(*(_QWORD *)(v6 + 64), *(_QWORD *)(v6 + 56));
    v10 = *(_QWORD *)(v6 + 48);
    if ( first_gap_after <= v10 )
      return *(_QWORD *)(v6 + 48);
    v11 = v10 + v9;
    if ( first_gap_after < v11 || v11 == first_gap_after && *(_DWORD *)(v6 + 36) && (*(_BYTE *)(a1 + 200) & 0x40) == 0 )
      return first_gap_after;
    if ( ++v5 == *((_DWORD *)v3 + 70) )
    {
      if ( *v3 )
      {
        v5 = 0;
        v3 = (_QWORD *)*v3;
      }
    }
  }
  return -1;
}
