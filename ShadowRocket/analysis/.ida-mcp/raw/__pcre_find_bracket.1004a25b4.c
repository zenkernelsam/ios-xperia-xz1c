// __pcre_find_bracket @ 0x1004a25b4
unsigned __int8 *__fastcall _pcre_find_bracket(unsigned __int8 *result, int a2, int a3)
{
  unsigned int v3; // w13
  char v4; // w14
  __int64 v5; // x14
  int v6; // w14
  unsigned int v7; // w13

  while ( 1 )
  {
    while ( 1 )
    {
      v3 = *result;
      if ( v3 <= 0x60 )
        break;
      v4 = v3 - 124;
      if ( v3 - 124 > 0x1F )
      {
LABEL_18:
        if ( v3 == 97 )
        {
LABEL_21:
          v6 = result[3];
          goto LABEL_22;
        }
        if ( v3 == 112 )
        {
          result += __rev16(*(unsigned __int16 *)(result + 1));
        }
        else
        {
LABEL_24:
          result += _pcre_OP_lengths[*result];
          if ( a2 && v3 - 29 <= 0x37 )
          {
            v7 = *(result - 1);
            if ( v7 >= 0xC0 )
              result += _pcre_utf8_table4[v7 & 0x3F];
          }
        }
      }
      else if ( ((1 << v4) & 0xC600) != 0 )
      {
        if ( a3 == bswap32(*(unsigned __int16 *)(result + 3)) >> 16 )
          return result;
        result += _pcre_OP_lengths[*result];
      }
      else
      {
        if ( ((1 << v4) & 0xAA000000) != 0 )
        {
          v5 = result[1];
          goto LABEL_23;
        }
        if ( v3 != 124 )
          goto LABEL_18;
        if ( a3 < 0 )
          return result;
        result += 3;
      }
    }
    if ( *result <= 0x5Au )
      break;
    if ( v3 - 91 < 3 )
      goto LABEL_21;
    if ( v3 - 94 >= 3 )
      goto LABEL_24;
LABEL_12:
    v6 = result[1];
LABEL_22:
    v5 = 2LL * ((unsigned int)(v6 - 15) < 2);
LABEL_23:
    result += v5 + _pcre_OP_lengths[*result];
  }
  if ( v3 - 85 < 6 )
    goto LABEL_12;
  if ( *result )
    goto LABEL_24;
  return 0;
}
