// _nghttp3_qpack_context_dtable_top @ 0x100469234
__int64 __fastcall nghttp3_qpack_context_dtable_top(__int64 a1)
{
  if ( !*(_QWORD *)(a1 + 40) )
    sub_100526C28();
  return *(_QWORD *)nghttp3_ringbuf_get(a1, 0);
}
