// _nghttp2_check_header_value_rfc9113 @ 0x1004574fc
__int64 __fastcall nghttp2_check_header_value_rfc9113(unsigned __int8 *a1, __int64 a2)
{
  __int64 v2; // x8
  int v3; // w9
  int v4; // w9

  if ( !a2 )
    return 1;
  v2 = 0;
  v3 = *a1;
  if ( v3 != 9 && v3 != 32 )
  {
    v2 = 0;
    v4 = a1[a2 - 1];
    if ( v4 != 9 && v4 != 32 )
    {
      while ( byte_100669469[*a1] )
      {
        ++a1;
        if ( !--a2 )
          return 1;
      }
      return 0;
    }
  }
  return v2;
}
