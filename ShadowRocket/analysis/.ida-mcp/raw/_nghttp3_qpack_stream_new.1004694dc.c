// _nghttp3_qpack_stream_new @ 0x1004694dc
__int64 __fastcall nghttp3_qpack_stream_new(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  _QWORD *v7; // x22

  v6 = nghttp3_mem_malloc(a3, 96);
  if ( !v6 )
    return 4294966395LL;
  v7 = (_QWORD *)v6;
  nghttp3_ringbuf_init(v6 + 8, 0, 8);
  nghttp3_pq_init(v7 + 7, (__int64)sub_100469558, a3);
  *v7 = a2;
  *a1 = v7;
  return 0;
}
