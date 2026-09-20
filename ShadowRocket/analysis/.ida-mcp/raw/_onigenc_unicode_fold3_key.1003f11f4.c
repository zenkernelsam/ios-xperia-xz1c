// _onigenc_unicode_fold3_key @ 0x1003f11f4
__int64 __fastcall onigenc_unicode_fold3_key(int *a1)
{
  int v2; // w21
  int v3; // w21
  unsigned int v4; // w8
  __int64 v5; // x20

  v2 = byte_100654DDE[(unsigned __int8)onig_codes_byte_at((__int64)a1, 8)];
  v3 = byte_100654DDE[(unsigned __int8)onig_codes_byte_at((__int64)a1, 5)] + v2;
  v4 = v3 + byte_100654DDE[(unsigned __int8)onig_codes_byte_at((__int64)a1, 2)];
  if ( v4 > 0xD )
    return 0xFFFFFFFFLL;
  v5 = (unsigned int)*(__int16 *)&asc_1007080EA[2 * v4];
  if ( (unsigned int)onig_codes_cmp(a1, (int *)&OnigUnicodeFolds3[(unsigned int)v5], 3) )
    return 0xFFFFFFFFLL;
  return v5;
}
