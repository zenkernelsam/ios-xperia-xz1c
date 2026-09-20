// _nghttp2_hd_inflate_end_headers @ 0x100455a60
__int64 __fastcall nghttp2_hd_inflate_end_headers(__int64 a1)
{
  nghttp2_rcbuf_decref(*(_QWORD *)(a1 + 176));
  nghttp2_rcbuf_decref(*(_QWORD *)(a1 + 168));
  *(_QWORD *)(a1 + 168) = 0;
  *(_QWORD *)(a1 + 176) = 0;
  *(_DWORD *)(a1 + 228) = 1;
  return 0;
}
