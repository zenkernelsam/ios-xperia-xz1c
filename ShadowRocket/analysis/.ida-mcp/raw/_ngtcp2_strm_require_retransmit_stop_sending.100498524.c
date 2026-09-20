// _ngtcp2_strm_require_retransmit_stop_sending @ 0x100498524
bool __fastcall ngtcp2_strm_require_retransmit_stop_sending(__int64 a1)
{
  __int64 v3; // x0
  __int64 gap_offset; // x0

  if ( (*(_BYTE *)(a1 + 200) & 1) == 0 )
    return 1;
  v3 = *(_QWORD *)(a1 + 112);
  if ( v3 )
    gap_offset = ngtcp2_rob_first_gap_offset(v3);
  else
    gap_offset = *(_QWORD *)(a1 + 120);
  return gap_offset != *(_QWORD *)(a1 + 128);
}
