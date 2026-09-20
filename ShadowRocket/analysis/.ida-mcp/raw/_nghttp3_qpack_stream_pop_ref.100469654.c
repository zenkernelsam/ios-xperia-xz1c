// _nghttp3_qpack_stream_pop_ref @ 0x100469654
__int64 __fastcall nghttp3_qpack_stream_pop_ref(__int64 a1)
{
  _QWORD **v2; // x0

  if ( !*(_QWORD *)(a1 + 48) )
    sub_100526CA0();
  v2 = (_QWORD **)nghttp3_ringbuf_get(a1 + 8, 0);
  if ( **v2 == -1 )
    sub_100526C78();
  nghttp3_pq_remove(a1 + 56, *v2);
  return nghttp3_ringbuf_pop_front(a1 + 8);
}
