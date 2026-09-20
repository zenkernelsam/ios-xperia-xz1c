// _ngtcp2_strm_require_retransmit_reset_stream @ 0x10049850c
bool __fastcall ngtcp2_strm_require_retransmit_reset_stream(__int64 a1)
{
  return !ngtcp2_strm_is_all_tx_data_fin_acked(a1);
}
