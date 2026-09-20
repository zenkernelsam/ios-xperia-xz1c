// _nghttp2_frame_unpack_goaway_payload @ 0x100453f8c
__int64 __fastcall nghttp2_frame_unpack_goaway_payload(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 result; // x0

  *(_DWORD *)(a1 + 16) = nghttp2_get_uint32(a2) & 0x7FFFFFFF;
  result = nghttp2_get_uint32(a2 + 4);
  *(_DWORD *)(a1 + 20) = result;
  *(_QWORD *)(a1 + 24) = a3;
  *(_QWORD *)(a1 + 32) = a4;
  return result;
}
