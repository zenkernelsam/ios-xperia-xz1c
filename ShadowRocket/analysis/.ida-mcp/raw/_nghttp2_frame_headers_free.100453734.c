// _nghttp2_frame_headers_free @ 0x100453734
__int64 __fastcall nghttp2_frame_headers_free(__int64 a1, __int64 a2)
{
  return nghttp2_mem_free(a2, *(_QWORD *)(a1 + 40));
}
