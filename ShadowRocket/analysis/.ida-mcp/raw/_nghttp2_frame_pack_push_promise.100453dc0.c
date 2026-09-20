// _nghttp2_frame_pack_push_promise @ 0x100453dc0
__int64 __fastcall nghttp2_frame_pack_push_promise(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x22
  __int64 v6; // x8
  unsigned int v7; // w0
  __int64 v8; // x21
  __int64 v9; // x0

  v3 = a1[1];
  if ( *a1 != v3 )
    sub_100524E78();
  v6 = *(_QWORD *)(v3 + 24) + 4LL;
  *(_QWORD *)(v3 + 24) = v6;
  *(_QWORD *)(v3 + 32) = v6;
  v7 = nghttp2_hd_deflate_hd_bufs(a3, a1, *(_QWORD *)(a2 + 24), *(_QWORD *)(a2 + 32));
  if ( v7 == -502 )
    v8 = 4294966773LL;
  else
    v8 = v7;
  v9 = *(_QWORD *)(v3 + 24) - 4LL;
  *(_QWORD *)(v3 + 24) = v9;
  if ( !(_DWORD)v8 )
  {
    nghttp2_put_uint32be(v9, *(unsigned int *)(a2 + 40));
    *(_QWORD *)(a2 + 16) = 0;
    *(_QWORD *)a2 = nghttp2_bufs_len(a1);
    sub_100453A10(a1, a2);
  }
  return v8;
}
