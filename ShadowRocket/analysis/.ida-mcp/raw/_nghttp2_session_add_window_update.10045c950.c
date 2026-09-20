// _nghttp2_session_add_window_update @ 0x10045c950 size=0x98
__int64 __fastcall nghttp2_session_add_window_update(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x20
  __int64 v10; // x21

  v8 = nghttp2_mem_malloc(a1 + 2376, 160);
  if ( !v8 )
    return 4294966395LL;
  v9 = v8;
  nghttp2_outbound_item_init(v8);
  nghttp2_frame_window_update_init(v9, a2, a3, a4);
  v10 = nghttp2_session_add_item(a1, v9);
  if ( (_DWORD)v10 )
  {
    nghttp2_frame_window_update_free(v9);
    nghttp2_mem_free(a1 + 2376, v9);
  }
  return v10;
}