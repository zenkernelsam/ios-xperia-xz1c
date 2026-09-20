// _nghttp2_frame_unpack_priority_update_payload @ 0x1004543b0
__int64 __fastcall nghttp2_frame_unpack_priority_update_payload(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  __int64 v5; // x21
  __int64 result; // x0
  __int64 v7; // x8

  if ( a3 <= 3 )
    sub_100525058();
  v5 = *(_QWORD *)(a1 + 16);
  result = nghttp2_get_uint32(a2);
  *(_DWORD *)v5 = result & 0x7FFFFFFF;
  v7 = a2 + 4;
  if ( a3 == 4 )
    v7 = 0;
  *(_QWORD *)(v5 + 8) = v7;
  *(_QWORD *)(v5 + 16) = a3 - 4;
  return result;
}
