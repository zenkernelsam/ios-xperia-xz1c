// _nghttp2_session_update_recv_stream_window_size @ 0x10045c8b0 size=0xa0
__int64 __fastcall nghttp2_session_update_recv_stream_window_size(__int64 a1, __int64 a2, int a3, int a4)
{
  int v5; // w8
  __int64 result; // x0

  v5 = *(_DWORD *)(a2 + 88);
  if ( v5 > *(_DWORD *)(a2 + 100) - a3 || v5 > (a3 ^ 0x7FFFFFFF) )
    return sub_100458DE8(a1, *(_DWORD *)(a1 + 2620), 3, 0);
  *(_DWORD *)(a2 + 88) = v5 + a3;
  if ( !a4 || (*(_BYTE *)(a1 + 2724) & 1) != 0 || *(_BYTE *)(a2 + 119) )
    return 0;
  result = nghttp2_should_send_window_update();
  if ( (_DWORD)result )
  {
    result = nghttp2_session_add_window_update(a1, 0, *(unsigned int *)(a2 + 80), *(unsigned int *)(a2 + 88));
    if ( !(_DWORD)result )
      *(_DWORD *)(a2 + 88) = 0;
  }
  return result;
}