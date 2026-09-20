// _nghttp2_frame_pack_goaway @ 0x100453f00
__int64 __fastcall nghttp2_frame_pack_goaway(__int64 *a1, __int64 a2)
{
  __int64 v2; // x21
  __int64 v5; // x0
  __int64 v6; // x0
  __int64 result; // x0

  v2 = *a1;
  if ( *a1 != a1[1] )
    sub_100524EF0();
  v5 = *(_QWORD *)(v2 + 24) - 9LL;
  *(_QWORD *)(v2 + 24) = v5;
  nghttp2_frame_pack_frame_hd(v5, a2);
  nghttp2_put_uint32be(*(_QWORD *)(v2 + 32), *(unsigned int *)(a2 + 16));
  v6 = *(_QWORD *)(v2 + 32) + 4LL;
  *(_QWORD *)(v2 + 32) = v6;
  nghttp2_put_uint32be(v6, *(unsigned int *)(a2 + 20));
  *(_QWORD *)(v2 + 32) += 4LL;
  LODWORD(result) = nghttp2_bufs_add((__int64)a1, *(_QWORD *)(a2 + 24), *(_QWORD *)(a2 + 32));
  if ( (_DWORD)result == -502 )
    return 4294966774LL;
  else
    return (unsigned int)result;
}
