// _nghttp3_stream_get_buffered_datalen @ 0x10046dd60
__int64 __fastcall nghttp3_stream_get_buffered_datalen(__int64 a1)
{
  __int64 v1; // x22
  unsigned __int64 v3; // x21
  __int64 v4; // x20
  __int64 v5; // x0

  v1 = *(_QWORD *)(a1 + 256);
  if ( !v1 )
    return 0;
  v3 = 0;
  v4 = 0;
  do
  {
    v5 = nghttp3_ringbuf_get((_QWORD *)(a1 + 216), v3);
    v4 += nghttp3_buf_len(v5);
    ++v3;
  }
  while ( v1 != v3 );
  return v4;
}
