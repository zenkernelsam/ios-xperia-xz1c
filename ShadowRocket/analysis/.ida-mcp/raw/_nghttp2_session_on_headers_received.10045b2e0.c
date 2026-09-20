// _nghttp2_session_on_headers_received @ 0x10045b2e0 size=0xac
__int64 __fastcall nghttp2_session_on_headers_received(__int64 a1, __int64 a2, int *a3)
{
  int v3; // w8
  char v4; // w9
  int v5; // w8
  __int64 (*v6)(void); // x8
  int v7; // w0
  unsigned int v8; // w8
  __int64 result; // x0
  const char *v10; // x3
  __int64 v11; // x2

  v3 = *(_DWORD *)(a2 + 8);
  if ( !v3 )
  {
    v10 = "HEADERS: stream_id == 0";
    v11 = 4294966791LL;
    goto LABEL_14;
  }
  if ( (*((_BYTE *)a3 + 117) & 1) != 0 )
  {
    v10 = "HEADERS: stream closed";
    v11 = 4294966786LL;
LABEL_14:
    LODWORD(result) = sub_10045B4C8(a1, a2, v11, v10);
    if ( (int)result <= -901 )
      return (unsigned int)result;
    else
      return 4294967193LL;
  }
  v4 = (*(_BYTE *)(a1 + 2739) == 0) ^ v3;
  v5 = *a3;
  if ( (v4 & 1) != 0 )
  {
    if ( v5 != 3 )
      goto LABEL_5;
    return 4294967193LL;
  }
  if ( v5 != 2 )
    return 4294967193LL;
LABEL_5:
  v6 = *(__int64 (**)(void))(a1 + 2232);
  if ( !v6 )
    return 0;
  v7 = v6();
  if ( v7 )
    v8 = -902;
  else
    v8 = 0;
  if ( v7 == -521 )
    return 4294966775LL;
  else
    return v8;
}