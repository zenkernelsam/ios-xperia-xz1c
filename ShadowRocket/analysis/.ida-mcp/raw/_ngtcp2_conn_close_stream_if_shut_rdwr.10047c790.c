// _ngtcp2_conn_close_stream_if_shut_rdwr @ 0x10047c790
__int64 __fastcall ngtcp2_conn_close_stream_if_shut_rdwr(_QWORD *a1, __int64 a2)
{
  int v2; // w8

  v2 = *(_DWORD *)(a2 + 200);
  if ( (~v2 & 3) != 0 )
    return 0;
  if ( (v2 & 8) == 0 )
  {
    if ( ngtcp2_strm_rx_offset(a2) != *(_QWORD *)(a2 + 128) )
      return 0;
    v2 = *(_DWORD *)(a2 + 200);
  }
  if ( (~v2 & 0x24) == 0 || (unsigned int)ngtcp2_strm_is_all_tx_data_fin_acked(a2) )
    return ngtcp2_conn_close_stream(a1, a2);
  return 0;
}
