// _nghttp3_qpack_stream_del @ 0x10046956c
__int64 __fastcall nghttp3_qpack_stream_del(__int64 result, __int64 a2)
{
  __int64 v3; // x19
  __int64 v4; // x22
  __int64 i; // x21
  __int64 *v6; // x0

  if ( result )
  {
    v3 = result;
    nghttp3_pq_free((__int64 *)(result + 56));
    v4 = *(_QWORD *)(v3 + 48);
    if ( v4 )
    {
      for ( i = 0; i != v4; ++i )
      {
        v6 = (__int64 *)nghttp3_ringbuf_get(v3 + 8, i);
        nghttp3_mem_free(a2, *v6);
      }
    }
    nghttp3_ringbuf_free(v3 + 8);
    return nghttp3_mem_free(a2, v3);
  }
  return result;
}
