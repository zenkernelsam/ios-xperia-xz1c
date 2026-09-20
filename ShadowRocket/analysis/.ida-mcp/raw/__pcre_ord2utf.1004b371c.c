// __pcre_ord2utf @ 0x1004b371c
__int64 __fastcall _pcre_ord2utf(unsigned int a1, __int64 a2)
{
  __int64 v2; // x8
  _BYTE *v3; // x1
  unsigned int v4; // w10

  v2 = 0;
  while ( _pcre_utf8_table1[v2] < (signed int)a1 )
  {
    if ( ++v2 == 6 )
    {
      LODWORD(v2) = 6;
      break;
    }
  }
  v3 = (_BYTE *)(a2 + (unsigned int)v2);
  if ( (int)v2 >= 1 )
  {
    v4 = v2 + 1;
    do
    {
      *v3-- = a1 & 0x3F | 0x80;
      a1 >>= 6;
      --v4;
    }
    while ( v4 > 1 );
  }
  *v3 = _pcre_utf8_table2[4 * (unsigned int)v2] | a1;
  return (unsigned int)(v2 + 1);
}
