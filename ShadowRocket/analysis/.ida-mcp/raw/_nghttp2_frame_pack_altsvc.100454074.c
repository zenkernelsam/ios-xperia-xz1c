// _nghttp2_frame_pack_altsvc @ 0x100454074
__int64 __fastcall nghttp2_frame_pack_altsvc(__int64 a1, __int64 a2)
{
  __int64 v2; // x20
  __int64 v3; // x21
  __int64 v5; // x0
  __int64 result; // x0

  v2 = *(_QWORD *)(a2 + 16);
  v3 = *(_QWORD *)a1;
  if ( *(_QWORD *)(*(_QWORD *)a1 + 16LL) - *(_QWORD *)(*(_QWORD *)a1 + 32LL) < (unsigned __int64)(*(_QWORD *)(v2 + 8)
                                                                                                + *(_QWORD *)(v2 + 24)
                                                                                                + 2LL) )
    sub_100524FB8();
  v5 = *(_QWORD *)(v3 + 24) - 9LL;
  *(_QWORD *)(v3 + 24) = v5;
  nghttp2_frame_pack_frame_hd(v5, a2);
  nghttp2_put_uint16be(*(_QWORD *)(v3 + 32), *(unsigned __int16 *)(v2 + 8));
  *(_QWORD *)(v3 + 32) += 2LL;
  if ( (unsigned int)nghttp2_bufs_add(a1, *(_QWORD *)v2, *(_QWORD *)(v2 + 8)) )
    sub_100524F68();
  result = nghttp2_bufs_add(a1, *(_QWORD *)(v2 + 16), *(_QWORD *)(v2 + 24));
  if ( (_DWORD)result )
    sub_100524F90();
  return result;
}
