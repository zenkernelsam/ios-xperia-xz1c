// _nghttp2_session_on_push_promise_received @ 0x10045bddc size=0x1b8
__int64 __fastcall nghttp2_session_on_push_promise_received(__int64 a1, __int64 a2)
{
  __int64 v2; // x19
  __int64 v3; // x20
  int v4; // w8
  const char *v5; // x3
  __int64 v6; // x2
  __int64 result; // x0
  int v8; // w9
  __int64 stream; // x0
  __int64 (__fastcall *v10)(__int64, __int64, _QWORD); // x8
  int v11; // w0
  unsigned int v12; // w8

  v2 = a2;
  v3 = a1;
  v4 = *(_DWORD *)(a2 + 8);
  if ( !v4 )
  {
    v5 = "PUSH_PROMISE: stream_id == 0";
    goto LABEL_5;
  }
  if ( *(_BYTE *)(a1 + 2739) || !*(_DWORD *)(a1 + 2696) )
  {
    v5 = "PUSH_PROMISE: push disabled";
LABEL_5:
    v6 = 4294966791LL;
    goto LABEL_6;
  }
  if ( (v4 & 1) == 0 )
  {
    v5 = "PUSH_PROMISE: invalid stream_id";
    goto LABEL_5;
  }
  if ( (*(_BYTE *)(a1 + 2740) & 5) != 0 )
    return 4294967193LL;
  v8 = *(_DWORD *)(a2 + 40);
  if ( (v8 != 0) == (v8 & 1) || *(_DWORD *)(a1 + 2616) >= v8 )
  {
    v5 = "PUSH_PROMISE: invalid promised_stream_id";
    goto LABEL_5;
  }
  if ( *(_DWORD *)(a1 + 2612) < v4 )
  {
    v5 = "PUSH_PROMISE: stream in idle";
    goto LABEL_5;
  }
  *(_DWORD *)(a1 + 2616) = v8;
  stream = nghttp2_session_get_stream(a1, *(unsigned int *)(a2 + 8));
  if ( stream && *(_DWORD *)stream != 3 && *(_BYTE *)(v3 + 2736) && *(_QWORD *)(v3 + 2520) < *(_QWORD *)(v3 + 2528) )
  {
    if ( (*(_BYTE *)(stream + 117) & 1) != 0 )
    {
      v5 = "PUSH_PROMISE: stream closed";
      a1 = v3;
      a2 = v2;
      v6 = 4294966786LL;
LABEL_6:
      LODWORD(result) = sub_10045B4C8(a1, a2, v6, v5);
      if ( (int)result <= -901 )
        return (unsigned int)result;
      else
        return 4294967193LL;
    }
    if ( nghttp2_session_open_stream(v3, *(unsigned int *)(v2 + 40), 0, 4, 0) )
    {
      *(_DWORD *)(v3 + 2620) = *(_DWORD *)(v3 + 2616);
      v10 = *(__int64 (__fastcall **)(__int64, __int64, _QWORD))(v3 + 2232);
      if ( v10 )
      {
        v11 = v10(v3, v2, *(_QWORD *)(v3 + 2416));
        if ( v11 )
          v12 = -902;
        else
          v12 = 0;
        if ( v11 == -521 )
          return 4294966775LL;
        else
          return v12;
      }
      else
      {
        return 0;
      }
    }
    else
    {
      return 4294966395LL;
    }
  }
  else
  {
    LODWORD(result) = sub_10045BF94(v3, *(unsigned int *)(v2 + 40), 0, 4294967189LL);
    if ( (_DWORD)result )
      return (unsigned int)result;
    else
      return 4294967193LL;
  }
}