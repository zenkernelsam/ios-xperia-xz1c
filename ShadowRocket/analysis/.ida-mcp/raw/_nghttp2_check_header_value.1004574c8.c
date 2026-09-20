// _nghttp2_check_header_value @ 0x1004574c8
__int64 __fastcall nghttp2_check_header_value(unsigned __int8 *a1, __int64 a2)
{
  if ( !a2 )
    return 1;
  while ( byte_100669469[*a1] )
  {
    ++a1;
    if ( !--a2 )
      return 1;
  }
  return 0;
}
