// _nghttp2_session_add_goaway @ 0x10045ecdc size=0x13c
__int64 __fastcall nghttp2_session_add_goaway(
        __int64 a1,
        unsigned int a2,
        __int64 a3,
        const void *a4,
        size_t a5,
        char a6)
{
  __int64 v12; // x20
  void *v13; // x24
  void *v14; // x0
  __int64 v15; // x0
  __int64 v16; // x25
  unsigned int v17; // w8
  __int64 v18; // x1

  if ( a2 && (*(_BYTE *)(a1 + 2739) == 0) == (a2 & 1) )
    return 4294966795LL;
  if ( a5 )
  {
    if ( a5 - 16377 < 0xFFFFFFFFFFFFBFFFLL )
      return 4294966795LL;
    v14 = (void *)nghttp2_mem_malloc(a1 + 2376, a5);
    if ( !v14 )
      return 4294966395LL;
    v13 = v14;
    memcpy(v14, a4, a5);
  }
  else
  {
    v13 = 0;
  }
  v15 = nghttp2_mem_malloc(a1 + 2376, 160);
  if ( !v15 )
  {
    nghttp2_mem_free(a1 + 2376, v13);
    return 4294966395LL;
  }
  v16 = v15;
  nghttp2_outbound_item_init();
  v17 = *(_DWORD *)(a1 + 2628);
  if ( (int)a2 >= (int)v17 )
    v18 = v17;
  else
    v18 = a2;
  nghttp2_frame_goaway_init(v16, v18, a3, v13, a5);
  *(_BYTE *)(v16 + 96) = a6;
  v12 = nghttp2_session_add_item(a1, v16);
  if ( (_DWORD)v12 )
  {
    nghttp2_frame_goaway_free(v16, a1 + 2376);
    nghttp2_mem_free(a1 + 2376, v16);
  }
  else
  {
    *(_BYTE *)(a1 + 2740) |= 0x10u;
  }
  return v12;
}