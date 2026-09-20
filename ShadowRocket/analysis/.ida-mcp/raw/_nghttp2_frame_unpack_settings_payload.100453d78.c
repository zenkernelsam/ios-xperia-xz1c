// _nghttp2_frame_unpack_settings_payload @ 0x100453d78
__int64 __fastcall nghttp2_frame_unpack_settings_payload(__int64 result, __int64 a2, __int64 a3)
{
  *(_QWORD *)(result + 16) = a3;
  *(_QWORD *)(result + 24) = a2;
  return result;
}
