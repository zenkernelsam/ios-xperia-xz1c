// _nghttp2_frame_unpack_ping_payload @ 0x100453ef4
__int64 __fastcall nghttp2_frame_unpack_ping_payload(__int64 result, _QWORD *a2)
{
  *(_QWORD *)(result + 16) = *a2;
  return result;
}
