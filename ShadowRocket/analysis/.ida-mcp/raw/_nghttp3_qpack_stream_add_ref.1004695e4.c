// _nghttp3_qpack_stream_add_ref @ 0x1004695e4
__int64 __fastcall nghttp3_qpack_stream_add_ref(__int64 a1, unsigned __int64 *a2)
{
  __int64 v4; // x1
  __int64 result; // x0
  unsigned __int64 **v6; // x8

  if ( !(unsigned int)nghttp3_ringbuf_full(a1 + 8)
    || ((unsigned __int64)(2LL * *(_QWORD *)(a1 + 48)) <= 4 ? (v4 = 4) : (v4 = 2LL * *(_QWORD *)(a1 + 48)),
        result = nghttp3_ringbuf_reserve(a1 + 8, v4),
        !(_DWORD)result) )
  {
    result = nghttp3_pq_push((__int64 *)(a1 + 56), a2);
    if ( !(_DWORD)result )
    {
      v6 = (unsigned __int64 **)nghttp3_ringbuf_push_back(a1 + 8);
      *v6 = a2;
      return 0;
    }
  }
  return result;
}
