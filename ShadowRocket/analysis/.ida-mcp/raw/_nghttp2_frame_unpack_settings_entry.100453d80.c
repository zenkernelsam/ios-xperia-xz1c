// _nghttp2_frame_unpack_settings_entry @ 0x100453d80
__int64 __fastcall nghttp2_frame_unpack_settings_entry(_DWORD *a1, __int64 a2)
{
  int uint16; // w21
  __int64 result; // x0

  uint16 = nghttp2_get_uint16(a2);
  result = nghttp2_get_uint32(a2 + 2);
  *a1 = uint16;
  a1[1] = result;
  return result;
}
