// _nghttp2_frame_unpack_push_promise_payload @ 0x100453e5c
__int64 __fastcall nghttp2_frame_unpack_push_promise_payload(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = nghttp2_get_uint32(a2);
  *(_DWORD *)(a1 + 40) = result & 0x7FFFFFFF;
  *(_QWORD *)(a1 + 24) = 0;
  *(_QWORD *)(a1 + 32) = 0;
  return result;
}
