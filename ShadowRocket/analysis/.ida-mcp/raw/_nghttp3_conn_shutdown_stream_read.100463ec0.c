// _nghttp3_conn_shutdown_stream_read @ 0x100463ec0
__int64 __fastcall nghttp3_conn_shutdown_stream_read(__int64 a1, unsigned __int64 a2)
{
  __int64 v4; // x0

  if ( (a2 & 0x8000000000000000LL) != 0 )
    sub_100526570();
  if ( a2 >> 62 )
    sub_100526548();
  if ( (unsigned int)nghttp3_client_stream_bidi(a2) )
  {
    v4 = nghttp3_map_find(a1 + 288, a2);
    if ( !v4 )
      return nghttp3_qpack_decoder_cancel_stream(a1 + 344, a2);
    if ( (*(_WORD *)(v4 + 640) & 0x200) == 0 )
    {
      *(_WORD *)(v4 + 640) |= 0x200u;
      return nghttp3_qpack_decoder_cancel_stream(a1 + 344, a2);
    }
  }
  return 0;
}
