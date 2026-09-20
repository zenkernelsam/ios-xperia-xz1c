// _nghttp2_frame_pack_window_update @ 0x100453fdc
__int64 __fastcall nghttp2_frame_pack_window_update(_QWORD *a1, __int64 a2)
{
  _QWORD *v2; // x20
  __int64 v4; // x0
  __int64 result; // x0

  v2 = (_QWORD *)*a1;
  if ( *a1 != a1[1] )
    sub_100524F18();
  if ( v2[2] - v2[4] <= 3u )
    sub_100524F40();
  v4 = v2[3] - 9LL;
  v2[3] = v4;
  nghttp2_frame_pack_frame_hd(v4, a2);
  result = nghttp2_put_uint32be(v2[4], *(unsigned int *)(a2 + 16));
  v2[4] += 4LL;
  return result;
}
