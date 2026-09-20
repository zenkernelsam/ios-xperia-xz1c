// _onigenc_unicode_is_code_ctype @ 0x1003f0a00
__int64 __fastcall onigenc_unicode_is_code_ctype(unsigned int a1, unsigned int a2)
{
  int v4; // w9
  unsigned int *v5; // x0

  if ( a1 <= 0xFF && a2 <= 0xE )
    return (word_100612A28[a1] >> a2) & 1;
  v4 = a2 - 629;
  if ( a2 < 0x275 )
  {
    v5 = (unsigned int *)*(&off_10072FE00 + a2);
    return onig_is_in_code_range(v5, a1);
  }
  if ( v4 < dword_100803158 )
  {
    v5 = (unsigned int *)qword_100803168[2 * v4 + 1];
    return onig_is_in_code_range(v5, a1);
  }
  return 4294967290LL;
}
