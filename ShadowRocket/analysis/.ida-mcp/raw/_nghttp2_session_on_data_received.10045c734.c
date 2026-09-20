// _nghttp2_session_on_data_received @ 0x10045c734 size=0x118
__int64 __fastcall nghttp2_session_on_data_received(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // x20
  unsigned int (__fastcall *v7)(__int64, __int64, _QWORD); // x8

  result = nghttp2_map_find(a1, *(unsigned int *)(a2 + 8));
  if ( result )
  {
    v5 = result;
    if ( (*(_BYTE *)(result + 116) & 2) != 0 )
      return 0;
    if ( *(_DWORD *)result == 3 || *(_DWORD *)result == 5 )
      return 0;
    if ( (*(_BYTE *)(a1 + 2724) & 4) == 0
      && (*(_BYTE *)(a2 + 13) & 1) != 0
      && (unsigned int)nghttp2_http_on_remote_end_stream(result) )
    {
      result = sub_10045BF94(a1, *(unsigned int *)(v5 + 80), a2, 4294966764LL);
      if ( (int)result >= -900 )
      {
        result = sub_10045C84C(a1);
        if ( !(_DWORD)result )
        {
          if ( *(_DWORD *)(a1 + 752) != 15 )
            nghttp2_stream_shutdown(v5, 1);
          return 0;
        }
      }
    }
    else
    {
      v7 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2176);
      if ( v7 && v7(a1, a2, *(_QWORD *)(a1 + 2416)) )
        return 4294966394LL;
      if ( (*(_BYTE *)(a2 + 13) & 1) == 0 )
        return 0;
      nghttp2_stream_shutdown(v5, 1);
      if ( (~*(unsigned __int8 *)(v5 + 117) & 3) != 0 )
        return 0;
      result = nghttp2_session_close_stream(a1, *(unsigned int *)(v5 + 80), 0);
      if ( (int)result >= -900 )
        return 0;
    }
  }
  return result;
}