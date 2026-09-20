// _nghttp2_frame_pack_settings @ 0x100453c98
__int64 __fastcall nghttp2_frame_pack_settings(_QWORD *a1, _QWORD *a2)
{
  _QWORD *v2; // x20
  __int64 v5; // x0
  __int64 v6; // x8

  v2 = (_QWORD *)*a1;
  if ( *a1 != a1[1] )
    sub_100524E50();
  if ( v2[2] - v2[4] < *a2 )
    return 4294966774LL;
  v5 = v2[3] - 9LL;
  v2[3] = v5;
  nghttp2_frame_pack_frame_hd(v5, (__int64)a2);
  v6 = nghttp2_frame_pack_settings_payload(v2[4], a2[3], a2[2]);
  v2[4] += v6;
  return 0;
}
