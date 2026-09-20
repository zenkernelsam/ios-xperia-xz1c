// _nghttp2_session_add_rst_stream_continue @ 0x100459b18 size=0x18c
__int64 __fastcall nghttp2_session_add_rst_stream_continue(__int64 a1, __int64 a2, __int64 a3, int a4)
{
  __int64 v8; // x0
  bool v9; // w8
  int v10; // w9
  __int64 v11; // x9
  int v12; // w10
  bool v13; // w8
  __int64 v14; // x0
  __int64 v15; // x23
  __int64 v16; // x21

  v8 = nghttp2_map_find(a1, a2);
  if ( !v8 || (*(_BYTE *)(v8 + 116) & 2) != 0 )
  {
    v9 = 0;
    if ( !(_DWORD)a2 )
      goto LABEL_8;
    goto LABEL_7;
  }
  if ( *(_DWORD *)v8 == 3 )
    return 0;
  v9 = *(_DWORD *)v8 != 5;
  if ( (_DWORD)a2 )
  {
LABEL_7:
    v10 = *(unsigned __int8 *)(a1 + 2739);
    if ( (((*(_BYTE *)(a1 + 2739) == 0) ^ (unsigned int)a2) & 1) != 0 )
      goto LABEL_8;
    if ( *(_DWORD *)(a1 + 2608) > (unsigned int)a2 )
      goto LABEL_12;
    return 0;
  }
LABEL_8:
  if ( *(_DWORD *)(a1 + 2616) < (int)a2 )
    return 0;
  if ( !(_DWORD)a2 )
    goto LABEL_22;
  v10 = *(unsigned __int8 *)(a1 + 2739);
LABEL_12:
  if ( !v10 && (a2 & 1) != 0 )
  {
    v11 = *(_QWORD *)(a1 + 104);
    if ( v11 )
    {
      if ( *(_BYTE *)(v11 + 12) != 1 )
        sub_100525288();
      if ( *(_DWORD *)(v11 + 8) <= (int)a2 )
      {
        while ( 1 )
        {
          v12 = *(_DWORD *)(v11 + 8);
          if ( v12 >= (int)a2 )
            break;
          v11 = *(_QWORD *)(v11 + 144);
          if ( !v11 )
            goto LABEL_22;
        }
        if ( v12 <= (int)a2 && !*(_BYTE *)(v11 + 132) )
        {
          v16 = 0;
          *(_DWORD *)(v11 + 128) = a3;
          *(_BYTE *)(v11 + 132) = 1;
          return v16;
        }
      }
    }
  }
LABEL_22:
  v13 = !v9;
  if ( a4 )
    v13 = 0;
  if ( v13 )
    return 0;
  v14 = nghttp2_mem_malloc(a1 + 2376, 160);
  if ( !v14 )
    return 4294966395LL;
  v15 = v14;
  nghttp2_outbound_item_init();
  nghttp2_frame_rst_stream_init(v15, a2, a3);
  *(_BYTE *)(v15 + 96) = a4 != 0;
  v16 = nghttp2_session_add_item(a1, v15);
  if ( (_DWORD)v16 )
  {
    nghttp2_frame_rst_stream_free(v15);
    nghttp2_mem_free(a1 + 2376, v15);
  }
  return v16;
}