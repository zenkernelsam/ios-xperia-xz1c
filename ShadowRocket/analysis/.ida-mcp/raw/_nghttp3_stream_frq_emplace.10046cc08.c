// _nghttp3_stream_frq_emplace @ 0x10046cc08
__int64 __fastcall nghttp3_stream_frq_emplace(__int64 a1, __int64 *a2)
{
  unsigned __int64 v4; // x1
  __int64 result; // x0
  __int64 v6; // x8

  if ( !nghttp3_ringbuf_full(a1 + 72)
    || ((unsigned __int64)(2LL * *(_QWORD *)(a1 + 112)) <= 4 ? (v4 = 4) : (v4 = 2LL * *(_QWORD *)(a1 + 112)),
        result = nghttp3_ringbuf_reserve((__int64 *)(a1 + 72), v4),
        !(_DWORD)result) )
  {
    v6 = nghttp3_ringbuf_push_back((_QWORD *)(a1 + 72));
    *a2 = v6;
    return 0;
  }
  return result;
}
