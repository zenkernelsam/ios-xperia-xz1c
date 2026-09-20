// _nghttp2_session_set_stream_user_data @ 0x10045f190 size=0xc0
__int64 __fastcall nghttp2_session_set_stream_user_data(__int64 a1, __int64 a2, __int64 a3)
{
  signed int v4; // w20
  __int64 v6; // x0
  __int64 result; // x0
  __int64 v8; // x8
  int v9; // w9
  _QWORD *v10; // x8

  v4 = a2;
  v6 = nghttp2_map_find(a1, a2);
  if ( v6 && (*(_BYTE *)(v6 + 116) & 2) == 0 && *(_DWORD *)v6 != 5 )
  {
    v10 = (_QWORD *)(v6 + 56);
LABEL_14:
    *v10 = a3;
    return 0;
  }
  result = 4294966795LL;
  if ( (v4 & 1) != 0 && !*(_BYTE *)(a1 + 2739) )
  {
    v8 = *(_QWORD *)(a1 + 104);
    if ( v8 )
    {
      if ( *(_BYTE *)(v8 + 12) != 1 )
        sub_100525878(4294966795LL);
      if ( *(_DWORD *)(v8 + 8) <= v4 && *(_DWORD *)(a1 + 2608) > (unsigned int)v4 )
      {
        while ( 1 )
        {
          v9 = *(_DWORD *)(v8 + 8);
          if ( v9 >= v4 )
            break;
          v8 = *(_QWORD *)(v8 + 144);
          if ( !v8 )
            return 4294966795LL;
        }
        if ( v9 > v4 )
          return 4294966795LL;
        v10 = (_QWORD *)(v8 + 120);
        goto LABEL_14;
      }
    }
  }
  return result;
}