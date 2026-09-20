// _nghttp3_conn_set_stream_user_data @ 0x100463fa0
__int64 __fastcall nghttp3_conn_set_stream_user_data(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x0
  __int64 v5; // x8

  v4 = nghttp3_map_find(a1 + 288, a2);
  if ( !v4 )
    return 4294967186LL;
  v5 = v4;
  *(_QWORD *)(v5 + 456) = a3;
  return 0;
}
