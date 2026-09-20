// _nghttp3_qpack_encoder_ack_header @ 0x100469fc0
__int64 __fastcall nghttp3_qpack_encoder_ack_header(_QWORD *a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x20
  __int64 v5; // x21
  __int64 v6; // x0
  __int64 v7; // x22
  unsigned __int64 v8; // x1
  __int64 v9; // x0
  _QWORD *v10; // x1

  v3 = nghttp3_map_find(a1 + 78, a2);
  if ( !v3 )
    return 4294966893LL;
  v4 = v3;
  if ( !*(_QWORD *)(v3 + 48) )
    sub_100526E30();
  v5 = a1[6];
  v6 = nghttp3_ringbuf_get(v3 + 8, 0);
  v7 = *(_QWORD *)v6;
  v8 = *(_QWORD *)(*(_QWORD *)v6 + 16LL);
  if ( a1[106] < v8 )
  {
    a1[106] = v8;
    nghttp3_qpack_encoder_unblock((__int64)a1, v8);
  }
  v9 = nghttp3_qpack_stream_pop_ref(v4);
  v10 = (_QWORD *)(v7 + 8);
  if ( *(_QWORD *)(v7 + 8) == -1 )
    sub_100526E08(v9, v10);
  nghttp3_pq_remove((__int64)(a1 + 101), v10);
  nghttp3_mem_free(v5, v7);
  if ( !*(_QWORD *)(v4 + 48) )
  {
    sub_10046A08C(a1, v4);
    nghttp3_qpack_stream_del(v4, v5);
  }
  return 0;
}
