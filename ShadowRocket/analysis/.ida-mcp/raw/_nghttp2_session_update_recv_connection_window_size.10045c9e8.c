// _nghttp2_session_update_recv_connection_window_size @ 0x10045c9e8 size=0x98
__int64 __fastcall nghttp2_session_update_recv_connection_window_size(__int64 a1, int a2)
{
  int v3; // w8
  __int64 result; // x0

  v3 = *(_DWORD *)(a1 + 2640);
  if ( v3 > *(_DWORD *)(a1 + 2652) - a2 || v3 > (a2 ^ 0x7FFFFFFF) )
    return sub_100458DE8(a1, *(_DWORD *)(a1 + 2620), 3, 0);
  *(_DWORD *)(a1 + 2640) = v3 + a2;
  if ( (*(_BYTE *)(a1 + 2724) & 1) != 0 || *(_BYTE *)(a1 + 2741) )
    return 0;
  result = nghttp2_should_send_window_update();
  if ( (_DWORD)result )
  {
    result = nghttp2_session_add_window_update(a1, 0, 0, *(unsigned int *)(a1 + 2640));
    if ( !(_DWORD)result )
      *(_DWORD *)(a1 + 2640) = 0;
  }
  return result;
}