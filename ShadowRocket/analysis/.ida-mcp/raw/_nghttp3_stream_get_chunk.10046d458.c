// _nghttp3_stream_get_chunk @ 0x10046d458
__int64 __fastcall nghttp3_stream_get_chunk(__int64 a1, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(a1 + 160);
  if ( !v2 )
    sub_100527420(a1, a2);
  return nghttp3_ringbuf_get((_QWORD *)(a1 + 120), v2 - 1);
}
