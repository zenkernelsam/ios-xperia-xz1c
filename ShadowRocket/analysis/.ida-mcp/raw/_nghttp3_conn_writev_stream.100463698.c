// _nghttp3_conn_writev_stream @ 0x100463698
__int64 __fastcall nghttp3_conn_writev_stream(_QWORD *a1, _QWORD *a2, _DWORD *a3, __int64 a4, __int64 a5)
{
  __int64 next_tx_stream; // x0
  __int64 v11; // x25
  __int64 v12; // x24
  __int64 v13; // x0
  int v14; // w0

  *a2 = -1;
  *a3 = 0;
  if ( !a5 )
    return 0;
  if ( a1[313] )
  {
    if ( !(unsigned int)nghttp3_stream_is_blocked() )
    {
      v13 = sub_100463804(a1, a2, a3, a4, a5, a1[313]);
      if ( v13 )
        return v13;
    }
  }
  if ( a1[315] && !(unsigned int)nghttp3_stream_is_blocked() )
  {
    v14 = nghttp3_stream_write_qpack_decoder_stream(a1[315]);
    if ( v14 )
      return v14;
    v13 = sub_100463804(a1, a2, a3, a4, a5, a1[315]);
    if ( v13 )
      return v13;
  }
  if ( a1[314] )
  {
    if ( !(unsigned int)nghttp3_stream_is_blocked() )
    {
      v13 = sub_100463804(a1, a2, a3, a4, a5, a1[314]);
      if ( v13 )
        return v13;
    }
  }
  next_tx_stream = nghttp3_conn_get_next_tx_stream(a1);
  if ( !next_tx_stream )
    return 0;
  v11 = next_tx_stream;
  v12 = sub_100463804(a1, a2, a3, a4, a5, next_tx_stream);
  if ( (v12 & 0x8000000000000000LL) == 0
    && (unsigned int)nghttp3_client_stream_bidi(*(_QWORD *)(v11 + 32))
    && !(unsigned int)nghttp3_stream_require_schedule(v11) )
  {
    nghttp3_conn_unschedule_stream(a1, v11);
  }
  return v12;
}
