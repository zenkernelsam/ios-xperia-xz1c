// _nghttp3_stream_ensure_chunk @ 0x10046d388
__int64 __fastcall nghttp3_stream_ensure_chunk(__int64 a1, unsigned __int64 a2)
{
  __int64 v4; // x22
  __int64 v5; // x0
  __int64 v6; // x8
  unsigned __int64 v7; // x20
  __int64 v8; // x0
  __int64 v9; // x21
  unsigned __int64 v10; // x1
  __int64 result; // x0
  _QWORD *v12; // x0

  v4 = *(_QWORD *)(a1 + 160);
  if ( v4 )
  {
    v5 = nghttp3_ringbuf_get((_QWORD *)(a1 + 120), v4 - 1);
    if ( nghttp3_buf_left(v5) >= a2 )
      return 0;
  }
  v6 = 256;
  do
  {
    v7 = v6;
    v6 *= 2;
  }
  while ( v7 < a2 );
  if ( v7 == 256 )
    v8 = nghttp3_objalloc_chunk_len_get(*(_QWORD **)(a1 + 8), 0x100u);
  else
    v8 = nghttp3_mem_malloc(*(_QWORD *)a1, v7);
  v9 = v8;
  if ( !v8 )
    return 4294966395LL;
  if ( !nghttp3_ringbuf_full(a1 + 120)
    || ((unsigned __int64)(2 * v4) <= 4 ? (v10 = 4) : (v10 = 2 * v4),
        result = nghttp3_ringbuf_reserve((__int64 *)(a1 + 120), v10),
        !(_DWORD)result) )
  {
    v12 = (_QWORD *)nghttp3_ringbuf_push_back((_QWORD *)(a1 + 120));
    nghttp3_buf_wrap_init(v12, v9, v7);
    return 0;
  }
  return result;
}
