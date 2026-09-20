// _nghttp3_qpack_decoder_free @ 0x10046a4f0
__int64 __fastcall nghttp3_qpack_decoder_free(__int64 *a1)
{
  nghttp3_buf_free((__int64)(a1 + 32), a1[6]);
  nghttp3_rcbuf_decref(a1[25]);
  nghttp3_rcbuf_decref(a1[24]);
  return sub_10046703C(a1);
}
