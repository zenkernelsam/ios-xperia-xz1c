// _nghttp2_session_on_request_headers_received @ 0x10045af48 size=0x1b4
__int64 __fastcall nghttp2_session_on_request_headers_received(__int64 a1, __int64 a2)
{
  __int64 v4; // x1
  unsigned __int64 v5; // x8
  __int64 v6; // x1
  const char *v7; // x3
  int v8; // w8
  __int64 v9; // x0
  __int64 v10; // x21
  int v11; // w0
  int v12; // w0
  __int64 (__fastcall *v14)(__int64, __int64, _QWORD); // x8
  int v15; // w0
  unsigned int v16; // w8

  v4 = *(unsigned int *)(a2 + 8);
  if ( !(_DWORD)v4 )
  {
    v7 = "request HEADERS: stream_id == 0";
    goto LABEL_24;
  }
  if ( !*(_BYTE *)(a1 + 2739) )
  {
    if ( (v4 & 1) != 0 )
      v8 = *(_DWORD *)(a1 + 2612);
    else
      v8 = *(_DWORD *)(a1 + 2616);
    if ( v8 < (int)v4 )
    {
      v7 = "request HEADERS: client received request";
      goto LABEL_24;
    }
    return 4294967193LL;
  }
  if ( (v4 & 1) == 0 || *(_DWORD *)(a1 + 2616) >= (int)v4 )
  {
    if ( (v4 & 1) == 0 )
    {
      v7 = "request HEADERS: invalid stream_id";
      goto LABEL_24;
    }
    v9 = nghttp2_map_find(a1, v4);
    if ( v9 )
    {
      v10 = 4294967193LL;
      if ( (*(_BYTE *)(v9 + 117) & 1) != 0 )
      {
        v11 = sub_10045B4C8(a1, a2, 4294966786LL, "HEADERS: stream closed");
        if ( v11 <= -901 )
          return (unsigned int)v11;
        else
          return 4294967193LL;
      }
      return v10;
    }
    return 4294967193LL;
  }
  *(_DWORD *)(a1 + 2616) = v4;
  v5 = *(_QWORD *)(a1 + 2512);
  if ( v5 >= *(unsigned int *)(a1 + 2700) )
  {
    v7 = "request HEADERS: max concurrent streams exceeded";
    goto LABEL_24;
  }
  if ( (*(_BYTE *)(a1 + 2740) & 5) != 0 )
    return 4294967193LL;
  v6 = *(unsigned int *)(a2 + 8);
  if ( *(_DWORD *)(a2 + 24) == (_DWORD)v6 )
  {
    v7 = "request HEADERS: depend on itself";
LABEL_24:
    v12 = sub_10045B4C8(a1, a2, 4294966791LL, v7);
    goto LABEL_25;
  }
  if ( v5 >= *(unsigned int *)(a1 + 2728) )
  {
    v12 = sub_10045BF94(a1, v6, a2, 4294966763LL);
LABEL_25:
    if ( v12 <= -901 )
      return (unsigned int)v12;
    else
      return 4294967193LL;
  }
  if ( !nghttp2_session_open_stream(a1, v6, 0, 1, 0) )
    return 4294966395LL;
  *(_DWORD *)(a1 + 2620) = *(_DWORD *)(a1 + 2616);
  v14 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2232);
  if ( !v14 )
    return 0;
  v15 = v14(a1, a2, *(_QWORD *)(a1 + 2416));
  if ( v15 )
    v16 = -902;
  else
    v16 = 0;
  if ( v15 == -521 )
    return 4294966775LL;
  else
    return v16;
}