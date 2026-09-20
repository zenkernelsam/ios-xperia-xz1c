// _nghttp2_check_method @ 0x100457568
__int64 __fastcall nghttp2_check_method(unsigned __int8 *a1, __int64 a2)
{
  if ( a2 )
  {
    while ( byte_100669769[*a1] )
    {
      ++a1;
      if ( !--a2 )
        return 1;
    }
  }
  return 0;
}
