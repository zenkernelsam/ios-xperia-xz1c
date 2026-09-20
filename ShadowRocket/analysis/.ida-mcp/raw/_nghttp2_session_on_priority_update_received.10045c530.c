// _nghttp2_session_on_priority_update_received @ 0x10045c530 size=0x198
__int64 __fastcall nghttp2_session_on_priority_update_received(__int64 a1, __int64 a2)
{
  const char *v4; // x3
  __int64 result; // x0
  unsigned int *v6; // x22
  __int64 v7; // x1
  bool v8; // zf
  __int64 v9; // x0
  __int64 v10; // x21
  __int64 v11; // x0
  __int64 v12; // x1
  int v13; // w8
  unsigned int (__fastcall *v14)(__int64, __int64, _QWORD); // x8
  __int64 v15; // [xsp+8h] [xbp-28h] BYREF

  if ( !*(_BYTE *)(a1 + 2739) )
    sub_1005255D0();
  if ( *(_DWORD *)(a2 + 8) )
  {
    v4 = "PRIORITY_UPDATE: stream_id == 0";
    return sub_10045B4C8(a1, a2, 4294966791LL, v4);
  }
  v6 = *(unsigned int **)(a2 + 16);
  v7 = *v6;
  if ( (_DWORD)v7 )
    v8 = (*v6 & 1) == 0;
  else
    v8 = 0;
  if ( v8 )
  {
    if ( *(_DWORD *)(a1 + 2612) < (int)v7 )
    {
      v4 = "PRIORITY_UPDATE: prioritizing idle push is not allowed";
      return sub_10045B4C8(a1, a2, 4294966791LL, v4);
    }
  }
  else
  {
    v9 = nghttp2_map_find(a1, v7);
    if ( v9 )
    {
      v10 = v9;
      if ( (*(_BYTE *)(v9 + 116) & 0x20) == 0 )
        goto LABEL_11;
    }
    else
    {
      v12 = *v6;
      if ( (_DWORD)v12 )
      {
        v13 = (*(_BYTE *)(a1 + 2739) == 0) == (*v6 & 1) ? *(_DWORD *)(a1 + 2612) : *(_DWORD *)(a1 + 2616);
        if ( v13 < (int)v12 )
        {
          if ( *(_QWORD *)(a1 + 2512) + *(_QWORD *)(a1 + 2544) >= (unsigned __int64)*(unsigned int *)(a1 + 2700) )
          {
            v4 = "PRIORITY_UPDATE: max concurrent streams exceeded";
            return sub_10045B4C8(a1, a2, 4294966791LL, v4);
          }
          v10 = nghttp2_session_open_stream(a1, v12, 0, 5, 0);
          if ( !v10 )
            return 4294966395LL;
LABEL_11:
          v15 = 3;
          if ( !(unsigned int)nghttp2_http_parse_priority(&v15, *((_QWORD *)v6 + 1), *((_QWORD *)v6 + 2)) )
          {
            v11 = nghttp2_extpri_to_uint8(&v15);
            result = sub_10045C6C8(a1, v10, v11);
            if ( (int)result < -900 )
              return result;
          }
        }
      }
    }
  }
  v14 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2176);
  if ( v14 && v14(a1, a2, *(_QWORD *)(a1 + 2416)) )
    return 4294966394LL;
  else
    return 0;
}