// _ngtcp2_conn_tx_strmq_top @ 0x10047d5f4
__int64 __fastcall ngtcp2_conn_tx_strmq_top(__int64 a1)
{
  if ( (unsigned int)ngtcp2_pq_empty(a1 + 5912) )
    sub_1005297C0();
  return ngtcp2_pq_top(a1 + 5912);
}
