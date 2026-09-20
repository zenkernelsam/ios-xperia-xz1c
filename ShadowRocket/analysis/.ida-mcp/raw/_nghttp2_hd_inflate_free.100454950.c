// _nghttp2_hd_inflate_free @ 0x100454950
__int64 __fastcall nghttp2_hd_inflate_free(_QWORD *a1)
{
  nghttp2_rcbuf_decref(a1[22]);
  nghttp2_rcbuf_decref(a1[21]);
  a1[21] = 0;
  a1[22] = 0;
  nghttp2_rcbuf_decref(a1[20]);
  nghttp2_rcbuf_decref(a1[19]);
  return sub_1004548DC(a1);
}
