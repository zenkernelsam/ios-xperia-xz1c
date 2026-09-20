// _nghttp3_conn_get_next_tx_stream @ 0x1004638d0
__int64 __fastcall nghttp3_conn_get_next_tx_stream(__int64 a1)
{
  __int64 v1; // x19
  __int64 v2; // x20

  v1 = a1 + 1768;
  v2 = 8;
  while ( (unsigned int)nghttp3_pq_empty(v1) )
  {
    v1 += 40;
    if ( !--v2 )
      return 0;
  }
  return nghttp3_pq_top(v1) - 24;
}
