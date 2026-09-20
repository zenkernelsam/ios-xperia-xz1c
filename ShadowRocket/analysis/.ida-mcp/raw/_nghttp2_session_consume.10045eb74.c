// _nghttp2_session_consume @ 0x10045eb74 size=0xc4
__int64 __fastcall nghttp2_session_consume(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  if ( !(_DWORD)a2 )
    return 4294966795LL;
  if ( (*(_BYTE *)(a1 + 2724) & 1) == 0 )
    return 4294966777LL;
  result = sub_10045F82C(a1);
  if ( (int)result >= -900 )
  {
    result = nghttp2_map_find(a1, a2);
    if ( result )
    {
      if ( (*(_BYTE *)(result + 116) & 2) != 0 || *(_DWORD *)result == 5 )
      {
        return 0;
      }
      else
      {
        LODWORD(result) = sub_10045F82C(a1);
        if ( (int)result <= -901 )
          return (unsigned int)result;
        else
          return 0;
      }
    }
  }
  return result;
}