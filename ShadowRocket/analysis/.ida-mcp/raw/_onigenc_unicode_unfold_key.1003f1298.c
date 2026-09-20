// _onigenc_unicode_unfold_key @ 0x1003f1298
char *__fastcall onigenc_unicode_unfold_key(int a1)
{
  int v1; // w20
  int v2; // w20
  unsigned int v3; // w8
  char *result; // x0
  int v5; // [xsp+Ch] [xbp-14h] BYREF

  v5 = a1;
  v1 = word_100659528[(unsigned __int8)onig_codes_byte_at((__int64)&v5, 2) + 35];
  v2 = word_100659528[(unsigned __int8)onig_codes_byte_at((__int64)&v5, 1) + 1] + v1;
  v3 = v2 + word_100659528[(unsigned __int8)onig_codes_byte_at((__int64)&v5, 0)];
  if ( v3 > 0x8C8 )
    return 0;
  result = (char *)&unk_100654EE0 + 8 * v3;
  if ( v5 != *(_DWORD *)result || *((__int16 *)result + 2) < 0 )
    return 0;
  return result;
}
