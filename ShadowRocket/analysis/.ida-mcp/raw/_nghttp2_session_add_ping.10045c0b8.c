// _nghttp2_session_add_ping @ 0x10045c0b8 size=0xbc
__int64 __fastcall nghttp2_session_add_ping(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x0
  __int64 v7; // x22
  __int64 v8; // x0
  __int64 v9; // x21

  if ( (a2 & 1) != 0 && *(_QWORD *)(a1 + 2560) >= *(_QWORD *)(a1 + 2568) )
    return 4294966392LL;
  v6 = nghttp2_mem_malloc(a1 + 2376, 160);
  if ( !v6 )
    return 4294966395LL;
  v7 = v6;
  nghttp2_outbound_item_init();
  nghttp2_frame_ping_init(v7, a2, a3);
  v8 = nghttp2_session_add_item(a1, v7);
  if ( (_DWORD)v8 )
  {
    v9 = v8;
    nghttp2_frame_ping_free(v7);
    nghttp2_mem_free(a1 + 2376, v7);
  }
  else
  {
    v9 = 0;
    if ( (a2 & 1) != 0 )
      ++*(_QWORD *)(a1 + 2560);
  }
  return v9;
}