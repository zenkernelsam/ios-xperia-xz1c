// _nghttp2_frame_pack_headers @ 0x100453904
__int64 __fastcall nghttp2_frame_pack_headers(_QWORD *a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x22
  __int64 v6; // x23
  __int64 v7; // x8
  __int64 v8; // x8
  unsigned int v9; // w0
  __int64 v10; // x21

  v3 = a1[1];
  if ( *a1 != v3 )
    sub_100524D88();
  if ( (*(_BYTE *)(a2 + 13) & 0x20) != 0 )
    v6 = -5;
  else
    v6 = 0;
  v7 = 5;
  if ( (*(_BYTE *)(a2 + 13) & 0x20) == 0 )
    v7 = 0;
  v8 = *(_QWORD *)(v3 + 24) + v7;
  *(_QWORD *)(v3 + 24) = v8;
  *(_QWORD *)(v3 + 32) = v8;
  v9 = nghttp2_hd_deflate_hd_bufs(a3, a1, *(_QWORD *)(a2 + 40), *(_QWORD *)(a2 + 48));
  if ( v9 == -502 )
    v10 = 4294966773LL;
  else
    v10 = v9;
  *(_QWORD *)(v3 + 24) += v6;
  if ( !(_DWORD)v10 )
  {
    if ( (*(_BYTE *)(a2 + 13) & 0x20) != 0 )
      nghttp2_frame_pack_priority_spec();
    *(_QWORD *)(a2 + 16) = 0;
    *(_QWORD *)a2 = nghttp2_bufs_len(a1);
    sub_100453A10(a1, a2);
  }
  return v10;
}
