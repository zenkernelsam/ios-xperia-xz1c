// _nghttp2_session_get_stream @ 0x100458e70 size=0x34
__int64 __fastcall nghttp2_session_get_stream(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = nghttp2_map_find(a1, a2);
  if ( result )
  {
    if ( (*(_BYTE *)(result + 116) & 2) != 0 )
    {
      return 0;
    }
    else if ( *(_DWORD *)result == 5 )
    {
      return 0;
    }
  }
  return result;
}