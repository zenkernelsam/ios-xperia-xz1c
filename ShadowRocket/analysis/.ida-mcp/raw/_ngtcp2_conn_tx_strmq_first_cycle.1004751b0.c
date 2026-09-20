// _ngtcp2_conn_tx_strmq_first_cycle @ 0x1004751b0
__int64 __fastcall ngtcp2_conn_tx_strmq_first_cycle(__int64 a1)
{
  if ( (unsigned int)ngtcp2_pq_empty(a1 + 5912) )
    return 0;
  else
    return *(_QWORD *)(ngtcp2_pq_top(a1 + 5912) + 8);
}
