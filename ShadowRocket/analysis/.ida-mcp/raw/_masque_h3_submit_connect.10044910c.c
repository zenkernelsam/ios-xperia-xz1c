// _masque_h3_submit_connect @ 0x10044910c
__int64 __fastcall masque_h3_submit_connect(__int64 a1)
{
  __int64 v2; // x0
  __int64 result; // x0
  char *v4; // x20
  char *v5; // x0
  char *v6; // x21
  char *v7; // x0
  const char *v8; // x0

  if ( !a1 )
    return 4294967294LL;
  if ( !*(_QWORD *)(a1 + 656) )
    return 4294967294LL;
  v2 = *(_QWORD *)(a1 + 528);
  if ( !v2 )
    return 4294967294LL;
  if ( (*(_QWORD *)(a1 + 520) & 0x8000000000000000LL) == 0 )
    return 0;
  if ( (unsigned int)ngtcp2_conn_open_bidi_stream(v2, a1 + 520, 0) )
    return 4294967291LL;
  v4 = *(char **)(a1 + 168);
  if ( v4 )
    v5 = strstr(*(char **)(a1 + 168), "://");
  else
    v5 = 0;
  if ( v5 )
    v6 = v5 + 3;
  else
    v6 = v4;
  if ( v6 && *v6 )
  {
    v7 = strchr(v6, 47);
    if ( v7 )
      strlen(v7);
    else
      strlen(v6);
  }
  result = nghttp3_conn_submit_request(*(_QWORD *)(a1 + 656));
  if ( (_DWORD)result )
  {
    if ( *(_BYTE *)(a1 + 128) == 1 )
    {
      if ( *(_QWORD *)(a1 + 136) )
      {
        v8 = (const char *)nghttp3_strerror(result);
        masque_log_write(a1, 0, "masque h3: submit CONNECT failed: %s", v8);
      }
    }
    return 4294967290LL;
  }
  return result;
}
