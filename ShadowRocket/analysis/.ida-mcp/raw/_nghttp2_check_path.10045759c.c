// _nghttp2_check_path @ 0x10045759c
__int64 __fastcall nghttp2_check_path(unsigned __int8 *a1, __int64 a2)
{
  if ( !a2 )
    return 1;
  while ( byte_100669569[*a1] )
  {
    ++a1;
    if ( !--a2 )
      return 1;
  }
  return 0;
}
