// _nghttp3_qpack_stream_context_free @ 0x10046afa8
__int64 __fastcall nghttp3_qpack_stream_context_free(__int64 a1)
{
  nghttp3_rcbuf_decref(*(_QWORD *)(a1 + 80));
  return nghttp3_rcbuf_decref(*(_QWORD *)(a1 + 72));
}
