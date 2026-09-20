// _nghttp2_session_on_rst_stream_received @ 0x10045b38c size=0x13c
__int64 __fastcall nghttp2_session_on_rst_stream_received(__int64 a1, __int64 a2)
{
  __int64 v4; // x1
  int v5; // w8
  const char *v6; // x3
  __int64 result; // x0
  __int64 v8; // x0
  unsigned int (__fastcall *v9)(__int64, __int64, _QWORD); // x8
  __int64 v10; // x0

  v4 = *(unsigned int *)(a2 + 8);
  if ( !(_DWORD)v4 )
  {
    v6 = "RST_STREAM: stream_id == 0";
    return sub_10045B4C8(a1, a2, 4294966791LL, v6);
  }
  if ( (*(_BYTE *)(a1 + 2739) == 0) == (v4 & 1) )
    v5 = *(_DWORD *)(a1 + 2612);
  else
    v5 = *(_DWORD *)(a1 + 2616);
  if ( v5 < (int)v4 )
  {
    v6 = "RST_STREAM: stream in idle";
    return sub_10045B4C8(a1, a2, 4294966791LL, v6);
  }
  v8 = nghttp2_map_find(a1, v4);
  if ( v8 && (*(_BYTE *)(v8 + 116) & 2) == 0 && *(_DWORD *)v8 != 5 )
    nghttp2_stream_shutdown(v8, 1);
  v9 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2176);
  if ( v9 && v9(a1, a2, *(_QWORD *)(a1 + 2416)) )
    return 4294966394LL;
  result = nghttp2_session_close_stream(a1, *(unsigned int *)(a2 + 8), *(unsigned int *)(a2 + 16));
  if ( (int)result >= -900 )
  {
    if ( !*(_BYTE *)(a1 + 2739) || (*(_BYTE *)(a1 + 2740) & 0x10) != 0 )
    {
      return 0;
    }
    else
    {
      v10 = nghttp2_time_now_sec();
      nghttp2_ratelim_update(a1 + 2432, v10);
      result = nghttp2_ratelim_drain(a1 + 2432, 1);
      if ( (_DWORD)result )
        return nghttp2_session_add_goaway(a1, *(_DWORD *)(a1 + 2616), 2, 0, 0, 0);
    }
  }
  return result;
}