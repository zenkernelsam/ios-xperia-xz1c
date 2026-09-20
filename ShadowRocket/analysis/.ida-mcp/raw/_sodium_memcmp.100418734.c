// _sodium_memcmp @ 0x100418734
__int64 __fastcall sodium_memcmp(char *a1, char *a2, __int64 a3)
{
  char v6; // w8
  char v7; // t1
  char v8; // t1
  unsigned __int8 v10; // [xsp+Fh] [xbp-21h]

  v10 = 0;
  j___sodium_dummy_symbol_to_prevent_memcmp_lto();
  for ( ; a3; --a3 )
  {
    v7 = *a1++;
    v6 = v7;
    v8 = *a2++;
    v10 |= v8 ^ v6;
  }
  return ((((unsigned int)v10 - 1) >> 8) & 1) - 1;
}
