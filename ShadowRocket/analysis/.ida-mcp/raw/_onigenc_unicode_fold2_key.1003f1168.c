// _onigenc_unicode_fold2_key @ 0x1003f1168
__int64 __fastcall onigenc_unicode_fold2_key(int *a1)
{
  int v2; // w21
  unsigned int v3; // w8
  __int64 v4; // x20

  v2 = byte_100654CDE[(unsigned __int8)onig_codes_byte_at((__int64)a1, 5)];
  v3 = byte_100654CDE[(unsigned __int8)onig_codes_byte_at((__int64)a1, 2)] + v2;
  if ( v3 > 0x3A )
    return 0xFFFFFFFFLL;
  v4 = (unsigned int)word_100654C68[v3];
  if ( (unsigned int)onig_codes_cmp(a1, (int *)&OnigUnicodeFolds2[(unsigned int)v4], 2) )
    return 0xFFFFFFFFLL;
  return v4;
}
