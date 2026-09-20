// _nghttp2_frame_pack_priority_update @ 0x100454328
__int64 __fastcall nghttp2_frame_pack_priority_update(__int64 a1, __int64 a2)
{
  unsigned int *v2; // x20
  __int64 v3; // x21
  __int64 v5; // x0
  __int64 result; // x0

  v2 = *(unsigned int **)(a2 + 16);
  v3 = *(_QWORD *)a1;
  if ( *(_QWORD *)(*(_QWORD *)a1 + 16LL) - *(_QWORD *)(*(_QWORD *)a1 + 32LL) < (unsigned __int64)(*((_QWORD *)v2 + 2)
                                                                                                + 4LL) )
    sub_100525030();
  v5 = *(_QWORD *)(v3 + 24) - 9LL;
  *(_QWORD *)(v3 + 24) = v5;
  nghttp2_frame_pack_frame_hd(v5, a2);
  nghttp2_put_uint32be(*(_QWORD *)(v3 + 32), *v2);
  *(_QWORD *)(v3 + 32) += 4LL;
  result = nghttp2_bufs_add(a1, *((_QWORD *)v2 + 1), *((_QWORD *)v2 + 2));
  if ( (_DWORD)result )
    sub_100525008();
  return result;
}
