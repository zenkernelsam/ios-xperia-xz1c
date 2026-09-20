// _nghttp3_conn_qpack_blocked_streams_pop @ 0x100463064
__int64 __fastcall nghttp3_conn_qpack_blocked_streams_pop(__int64 a1)
{
  if ( (unsigned int)nghttp3_pq_empty(a1 + 1688) )
    sub_100526200();
  return nghttp3_pq_pop(a1 + 1688);
}
