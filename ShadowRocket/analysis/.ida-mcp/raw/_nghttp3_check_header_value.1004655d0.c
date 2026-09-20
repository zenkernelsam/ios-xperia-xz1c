// _nghttp3_check_header_value @ 0x1004655d0
__int64 __fastcall nghttp3_check_header_value(unsigned __int8 *a1, __int64 a2)
{
  __int64 v2; // x8
  int v3; // w9
  int v4; // w9

  if ( !a2 )
    return 1;
  if ( a2 == 1 )
  {
    v2 = 0;
    v3 = *a1;
  }
  else
  {
    v2 = 0;
    v4 = *a1;
    if ( v4 == 9 || v4 == 32 )
      return v2;
    v2 = 0;
    v3 = a1[a2 - 1];
  }
  if ( v3 != 9 && v3 != 32 )
  {
    while ( 1 )
    {
      v2 = byte_10066A3B0[*a1];
      if ( !byte_10066A3B0[*a1] )
        break;
      ++a1;
      if ( !--a2 )
        return 1;
    }
  }
  return v2;
}
