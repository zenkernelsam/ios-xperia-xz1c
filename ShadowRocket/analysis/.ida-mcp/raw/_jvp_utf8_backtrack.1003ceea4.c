// _jvp_utf8_backtrack @ 0x1003ceea4
unsigned __int8 *__fastcall jvp_utf8_backtrack(unsigned __int8 *result, unsigned __int8 *a2, int *a3)
{
  int i; // w8
  int v4; // w10
  int v5; // w8

  if ( a2 > result )
    sub_100524854();
  if ( a2 == result )
    return a2;
  for ( i = -1; ; --i )
  {
    v4 = byte_10060F4C4[*result];
    if ( v4 != 255 )
      break;
    if ( --result < a2 )
      return 0;
  }
  if ( !byte_10060F4C4[*result] )
    return 0;
  v5 = v4 + i;
  if ( v5 < 0 )
    return 0;
  if ( a3 )
    *a3 = v5;
  return result;
}
