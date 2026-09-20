// _nghttp2_session_on_response_headers_received @ 0x10045b0fc size=0x9c
__int64 __fastcall nghttp2_session_on_response_headers_received(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 (*v3)(void); // x8
  int v4; // w0
  unsigned int v5; // w8
  __int64 result; // x0

  if ( *(_DWORD *)a3 != 1 || !*(_DWORD *)(a2 + 8) || (*(_BYTE *)(a1 + 2739) == 0) != (*(_DWORD *)(a2 + 8) & 1) )
    sub_100525530();
  if ( (*(_BYTE *)(a3 + 117) & 1) != 0 )
  {
    LODWORD(result) = sub_10045B4C8(a1, a2, 4294966786LL, "HEADERS: stream closed");
    if ( (int)result <= -901 )
      return (unsigned int)result;
    else
      return 4294967193LL;
  }
  else
  {
    *(_DWORD *)a3 = 2;
    v3 = *(__int64 (**)(void))(a1 + 2232);
    if ( v3 )
    {
      v4 = v3();
      if ( v4 )
        v5 = -902;
      else
        v5 = 0;
      if ( v4 == -521 )
        return 4294966775LL;
      else
        return v5;
    }
    else
    {
      return 0;
    }
  }
}