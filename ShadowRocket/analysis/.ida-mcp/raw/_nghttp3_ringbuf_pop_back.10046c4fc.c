// _nghttp3_ringbuf_pop_back @ 0x10046c4fc
__int64 __fastcall nghttp3_ringbuf_pop_back(__int64 result, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(result + 40);
  if ( !v2 )
    sub_100527240(result, a2);
  *(_QWORD *)(result + 40) = v2 - 1;
  return result;
}
