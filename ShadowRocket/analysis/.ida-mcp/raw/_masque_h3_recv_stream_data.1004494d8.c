// _masque_h3_recv_stream_data @ 0x1004494d8
__int64 __fastcall masque_h3_recv_stream_data(__int64 a1, __int64 a2)
{
  __int64 stream; // x0
  __int64 v5; // x20
  const char *v7; // x0

  if ( !a1 )
    return 4294967294LL;
  if ( !*(_QWORD *)(a1 + 656) )
    return 4294967294LL;
  stream = nghttp3_conn_read_stream();
  v5 = stream;
  if ( stream < 0 )
  {
    if ( *(_BYTE *)(a1 + 128) == 1 && *(_QWORD *)(a1 + 136) )
    {
      v7 = (const char *)nghttp3_strerror(stream);
      masque_log_write(a1, 0, "masque h3: read stream failed: %s", v7);
    }
    return 4294967290LL;
  }
  else
  {
    if ( stream )
    {
      ngtcp2_conn_extend_max_stream_offset(*(_QWORD *)(a1 + 528), a2, stream);
      ngtcp2_conn_extend_max_offset(*(_QWORD *)(a1 + 528), v5);
    }
    return 0;
  }
}
