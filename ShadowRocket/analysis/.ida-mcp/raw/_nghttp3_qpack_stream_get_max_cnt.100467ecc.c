// _nghttp3_qpack_stream_get_max_cnt @ 0x100467ecc
__int64 __fastcall nghttp3_qpack_stream_get_max_cnt(__int64 a1)
{
  __int64 v2; // x1

  if ( nghttp3_pq_empty(a1 + 56) )
    return 0;
  else
    return *(_QWORD *)(nghttp3_pq_top((_QWORD *)(a1 + 56), v2) + 16);
}
