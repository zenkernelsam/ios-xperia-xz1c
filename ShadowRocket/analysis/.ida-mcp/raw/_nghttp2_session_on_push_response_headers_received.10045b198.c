// _nghttp2_session_on_push_response_headers_received @ 0x10045b198 size=0x148
__int64 __fastcall nghttp2_session_on_push_response_headers_received(__int64 a1, __int64 a2, _DWORD *a3)
{
  __int64 v5; // x1
  const char *v6; // x3
  unsigned __int64 v7; // x8
  __int64 result; // x0
  __int64 (__fastcall *v10)(__int64, __int64, _QWORD); // x8
  int v11; // w0
  unsigned int v12; // w8

  if ( *a3 != 4 )
    sub_100525558();
  v5 = *(unsigned int *)(a2 + 8);
  if ( !(_DWORD)v5 )
  {
    v6 = "push response HEADERS: stream_id == 0";
    goto LABEL_10;
  }
  if ( *(_BYTE *)(a1 + 2739) )
  {
    v6 = "HEADERS: no HEADERS allowed from client in reserved state";
LABEL_10:
    LODWORD(result) = sub_10045B4C8(a1, a2, 4294966791LL, v6);
    goto LABEL_11;
  }
  v7 = *(_QWORD *)(a1 + 2512);
  if ( v7 >= *(unsigned int *)(a1 + 2700) )
  {
    v6 = "push response HEADERS: max concurrent streams exceeded";
    goto LABEL_10;
  }
  if ( (*(_BYTE *)(a1 + 2740) & 5) != 0 )
    return 4294967193LL;
  if ( v7 >= *(unsigned int *)(a1 + 2728) )
  {
    LODWORD(result) = sub_10045BF94(a1, v5, a2, 4294966763LL);
LABEL_11:
    if ( (int)result <= -901 )
      return (unsigned int)result;
    else
      return 4294967193LL;
  }
  nghttp2_stream_promise_fulfilled(a3);
  if ( !a3[20] || (*(_BYTE *)(a1 + 2739) == 0) != (a3[20] & 1) )
    --*(_QWORD *)(a1 + 2520);
  ++*(_QWORD *)(a1 + 2512);
  v10 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(a1 + 2232);
  if ( !v10 )
    return 0;
  v11 = v10(a1, a2, *(_QWORD *)(a1 + 2416));
  if ( v11 )
    v12 = -902;
  else
    v12 = 0;
  if ( v11 == -521 )
    return 4294966775LL;
  else
    return v12;
}