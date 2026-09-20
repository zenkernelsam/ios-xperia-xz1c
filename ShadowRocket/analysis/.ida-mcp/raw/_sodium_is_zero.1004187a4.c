// _sodium_is_zero @ 0x1004187a4
__int64 __fastcall sodium_is_zero(char *a1, __int64 a2)
{
  char v2; // t1
  unsigned __int8 i; // [xsp+Fh] [xbp-1h]

  for ( i = 0; a2; --a2 )
  {
    v2 = *a1++;
    i |= v2;
  }
  return (((unsigned int)i - 1) >> 8) & 1;
}
