// _nghttp2_session_on_window_update_received @ 0x10045c2cc size=0x1a8
__int64 __fastcall nghttp2_session_on_window_update_received(__int64 a1, __int64 a2)
{
  __int64 v3; // x20
  __int64 v4; // x1
  int v5; // w8
  int v6; // w8
  int v7; // w9
  __int64 v8; // x1
  __int64 v9; // x2
  const char *v10; // x3
  __int64 result; // x0
  __int64 v12; // x21
  unsigned int (__fastcall *v13)(__int64, __int64, _QWORD); // x8
  int v14; // w8
  int v15; // w9
  int v16; // w8

  v3 = a1;
  v4 = *(unsigned int *)(a2 + 8);
  if ( !(_DWORD)v4 )
  {
    v6 = *(_DWORD *)(a2 + 16);
    if ( v6 )
    {
      v7 = *(_DWORD *)(a1 + 2636);
      if ( (v6 ^ 0x7FFFFFFF) < v7 )
      {
        v8 = a2;
        v9 = 4294966772LL;
        v10 = 0;
        return sub_10045B4C8(a1, v8, v9, v10);
      }
      *(_DWORD *)(a1 + 2636) = v7 + v6;
      goto LABEL_18;
    }
LABEL_26:
    v10 = "WINDOW_UPDATE: window_size_increment == 0";
    goto LABEL_27;
  }
  if ( (*(_BYTE *)(a1 + 2739) == 0) == (v4 & 1) )
    v5 = *(_DWORD *)(a1 + 2612);
  else
    v5 = *(_DWORD *)(a1 + 2616);
  if ( v5 < (int)v4 )
  {
    v10 = "WINDOW_UPDATE to idle stream";
LABEL_27:
    a1 = v3;
    v8 = a2;
    v9 = 4294966791LL;
    return sub_10045B4C8(a1, v8, v9, v10);
  }
  result = nghttp2_map_find(a1, v4);
  if ( !result )
    return result;
  v12 = result;
  if ( (*(_BYTE *)(result + 116) & 2) != 0 || *(_DWORD *)result == 5 )
    return 0;
  if ( *(_DWORD *)result == 4
    && (!*(_DWORD *)(result + 80) || (*(_BYTE *)(v3 + 2739) == 0) != (*(_DWORD *)(result + 80) & 1)) )
  {
    v10 = "WINDOW_UPADATE to reserved stream";
    goto LABEL_27;
  }
  v14 = *(_DWORD *)(a2 + 16);
  if ( !v14 )
    goto LABEL_26;
  v15 = *(_DWORD *)(result + 84);
  if ( (v14 ^ 0x7FFFFFFF) < v15 )
  {
    v10 = "WINDOW_UPDATE: window size overflow";
    a1 = v3;
    v8 = a2;
    v9 = 4294966772LL;
    return sub_10045B4C8(a1, v8, v9, v10);
  }
  v16 = v15 + v14;
  *(_DWORD *)(result + 84) = v16;
  if ( v16 < 1
    || !(unsigned int)nghttp2_stream_check_deferred_by_flow_control(result)
    || (result = sub_10045F2B8(v3, v12, 4), (int)result >= -900) )
  {
LABEL_18:
    v13 = *(unsigned int (__fastcall **)(__int64, __int64, _QWORD))(v3 + 2176);
    if ( v13 && v13(v3, a2, *(_QWORD *)(v3 + 2416)) )
      return 4294966394LL;
    return 0;
  }
  return result;
}