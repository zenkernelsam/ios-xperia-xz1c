// _nghttp2_frame_unpack_priority_spec @ 0x100453b1c
__int64 __fastcall nghttp2_frame_unpack_priority_spec(__int64 a1, unsigned __int8 *a2)
{
  int uint32; // w0

  uint32 = nghttp2_get_uint32(a2);
  return nghttp2_priority_spec_init(a1, uint32 & 0x7FFFFFFF, (unsigned int)a2[4] + 1, *a2 >> 7);
}
