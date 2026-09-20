// _nghttp2_frame_pack_ping @ 0x100453e8c
__int64 __fastcall nghttp2_frame_pack_ping(__int64 *a1, __int64 a2)
{
  __int64 v2; // x20
  __int64 v3; // x0
  __int64 result; // x0

  v2 = *a1;
  if ( *a1 != a1[1] )
    sub_100524EA0();
  if ( *(_QWORD *)(v2 + 16) - *(_QWORD *)(v2 + 32) <= 7u )
    sub_100524EC8();
  v3 = *(_QWORD *)(v2 + 24) - 9LL;
  *(_QWORD *)(v2 + 24) = v3;
  nghttp2_frame_pack_frame_hd(v3, a2);
  result = nghttp2_cpymem(*(void **)(v2 + 32));
  *(_QWORD *)(v2 + 32) = result;
  return result;
}
