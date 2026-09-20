// _nghttp3_conn_unblock_stream @ 0x100463d1c
__int64 __fastcall nghttp3_conn_unblock_stream(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x20

  v3 = nghttp3_map_find(a1 + 288, a2);
  if ( v3
    && (v4 = v3, *(_WORD *)(v3 + 640) &= ~2u, (unsigned int)nghttp3_client_stream_bidi(*(_QWORD *)(v3 + 32)))
    && (unsigned int)nghttp3_stream_require_schedule(v4)
    && !(unsigned int)nghttp3_tnode_is_scheduled(v4 + 24) )
  {
    return nghttp3_conn_schedule_stream(a1, v4);
  }
  else
  {
    return 0;
  }
}
