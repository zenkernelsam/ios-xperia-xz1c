// _nghttp3_conn_shutdown_stream_write @ 0x100463cc0
__int64 __fastcall nghttp3_conn_shutdown_stream_write(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v4; // x20

  result = nghttp3_map_find(a1 + 288, a2);
  if ( result )
  {
    v4 = result;
    *(_WORD *)(result + 640) |= 0x100u;
    *(_QWORD *)(result + 496) = 0;
    result = nghttp3_client_stream_bidi(*(_QWORD *)(result + 32));
    if ( (_DWORD)result )
      return nghttp3_conn_unschedule_stream(a1, v4);
  }
  return result;
}
