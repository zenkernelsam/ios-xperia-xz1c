// _nghttp3_conn_close_stream2 @ 0x100463e18
__int64 __fastcall nghttp3_conn_close_stream2(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 v10; // x0
  __int64 v11; // x23

  v10 = nghttp3_map_find(a1 + 288, a3);
  if ( !v10 )
    return 4294967186LL;
  v11 = v10;
  if ( (unsigned int)nghttp3_stream_uni(a3) && *(_QWORD *)(v11 + 504) != -1 )
    return 4294966691LL;
  nghttp3_conn_unschedule_stream(a1, v11);
  return sub_100461FD0(a1, v11, a2, a4, a5);
}
