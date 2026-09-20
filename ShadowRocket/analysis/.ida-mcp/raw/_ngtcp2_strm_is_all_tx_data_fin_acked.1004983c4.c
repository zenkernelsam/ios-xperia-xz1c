// _ngtcp2_strm_is_all_tx_data_fin_acked @ 0x1004983c4
bool __fastcall ngtcp2_strm_is_all_tx_data_fin_acked(__int64 a1)
{
  __int64 v3; // x0
  __int64 gap_offset; // x0

  if ( (*(_BYTE *)(a1 + 200) & 0x40) == 0 )
    return 0;
  v3 = *(_QWORD *)(a1 + 24);
  if ( v3 )
    gap_offset = ngtcp2_gaptr_first_gap_offset(v3);
  else
    gap_offset = *(_QWORD *)(a1 + 32);
  return gap_offset == *(_QWORD *)(a1 + 48);
}
