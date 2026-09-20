// _nghttp3_stream_buffer_data @ 0x10046dc54
__int64 __fastcall nghttp3_stream_buffer_data(__int64 *a1, char *a2, size_t a3)
{
  __int64 v6; // x8
  __int64 v7; // x22
  unsigned __int64 v8; // x0
  size_t v9; // x23
  unsigned __int64 v10; // x1
  __int64 result; // x0
  __int64 v12; // x0
  __int64 v13; // x22
  __int64 v14; // x23
  unsigned __int64 v15; // x0
  size_t v16; // x22

  v6 = a1[32];
  if ( v6 )
  {
    v7 = nghttp3_ringbuf_get(a1 + 27, v6 - 1);
    v8 = nghttp3_buf_left(v7);
    if ( a3 >= v8 )
      v9 = v8;
    else
      v9 = a3;
    *(_QWORD *)(v7 + 24) = nghttp3_cpymem(*(char **)(v7 + 24), a2, v9);
    a2 += v9;
    a3 -= v9;
  }
  if ( !a3 )
    return 0;
  while ( 1 )
  {
    if ( nghttp3_ringbuf_full((__int64)(a1 + 27)) )
    {
      v10 = (unsigned __int64)(2 * a1[32]) <= 4 ? 4LL : 2 * a1[32];
      result = nghttp3_ringbuf_reserve(a1 + 27, v10);
      if ( (_DWORD)result )
        break;
    }
    v12 = nghttp3_mem_malloc(*a1, 0x4000);
    if ( !v12 )
      return 4294966395LL;
    v13 = v12;
    v14 = nghttp3_ringbuf_push_back(a1 + 27);
    nghttp3_buf_wrap_init((_QWORD *)v14, v13, 0x4000);
    v15 = nghttp3_buf_left(v14);
    if ( a3 >= v15 )
      v16 = v15;
    else
      v16 = a3;
    *(_QWORD *)(v14 + 24) = nghttp3_cpymem(*(char **)(v14 + 24), a2, v16);
    a2 += v16;
    a3 -= v16;
    if ( !a3 )
      return 0;
  }
  return result;
}
