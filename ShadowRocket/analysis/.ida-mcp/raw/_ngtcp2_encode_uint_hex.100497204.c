// _ngtcp2_encode_uint_hex @ 0x100497204
_BYTE *__fastcall ngtcp2_encode_uint_hex(_BYTE *result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x9
  __int64 i; // x8
  unsigned __int64 v4; // x11
  _BYTE *v5; // x11
  unsigned __int64 v6; // x9

  if ( a2 )
  {
    v2 = 0;
    for ( i = 48; ; i -= 8 )
    {
      v4 = a2 >> ((unsigned __int8)i + 8);
      if ( (_BYTE)v4 )
        break;
      if ( ++v2 == 8 )
        return result;
    }
    if ( (unsigned __int8)v4 >= 0x10u )
      *result++ = a0123456789abcd_3[(unsigned __int64)(unsigned __int8)v4 >> 4];
    *result = a0123456789abcd_3[v4 & 0xF];
    v5 = result + 1;
    if ( v2 > 6 )
    {
      ++result;
    }
    else
    {
      v6 = 7 - v2;
      do
      {
        *v5 = a0123456789abcd_3[(unsigned __int8)(a2 >> i) >> 4];
        result = v5 + 2;
        v5[1] = a0123456789abcd_3[(a2 >> i) & 0xF];
        i -= 8;
        v5 += 2;
        --v6;
      }
      while ( v6 );
    }
  }
  else
  {
    *result++ = 48;
  }
  return result;
}
