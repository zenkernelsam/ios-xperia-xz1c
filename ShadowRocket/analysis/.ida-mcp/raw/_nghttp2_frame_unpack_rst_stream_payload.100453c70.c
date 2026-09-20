// _nghttp2_frame_unpack_rst_stream_payload @ 0x100453c70
__int64 __fastcall nghttp2_frame_unpack_rst_stream_payload(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = nghttp2_get_uint32(a2);
  *(_DWORD *)(a1 + 16) = result;
  return result;
}
