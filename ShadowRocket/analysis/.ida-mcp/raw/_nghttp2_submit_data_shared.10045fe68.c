// _nghttp2_submit_data_shared @ 0x10045fe68
__int64 __fastcall nghttp2_submit_data_shared(__int64 a1, char a2, int a3, __int128 *a4)
{
  __int64 v8; // x0
  __int64 v9; // x20
  __int128 v10; // q0
  __int64 v11; // x21

  if ( !a3 )
    return 4294966795LL;
  v8 = nghttp2_mem_malloc(a1 + 2376, 160);
  if ( !v8 )
    return 4294966395LL;
  v9 = v8;
  nghttp2_outbound_item_init(v8);
  v10 = *a4;
  *(_QWORD *)(v9 + 112) = *((_QWORD *)a4 + 2);
  *(_OWORD *)(v9 + 96) = v10;
  *(_BYTE *)(v9 + 120) = a2 & 1;
  *(_WORD *)(v9 + 121) = 0;
  nghttp2_frame_data_init(v9, 0, a3);
  v11 = nghttp2_session_add_item(a1, v9);
  if ( (_DWORD)v11 )
  {
    nghttp2_frame_data_free();
    nghttp2_mem_free(a1 + 2376, v9);
  }
  return v11;
}
