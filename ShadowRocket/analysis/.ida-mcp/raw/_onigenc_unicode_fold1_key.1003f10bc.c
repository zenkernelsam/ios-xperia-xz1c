// _onigenc_unicode_fold1_key @ 0x1003f10bc
__int64 __fastcall onigenc_unicode_fold1_key(int *a1)
{
  int v2; // w21
  int v3; // w22
  unsigned int v4; // w8
  __int64 v5; // x20

  v2 = word_100654A62[(unsigned __int8)onig_codes_byte_at((__int64)a1, 2) + 3];
  v3 = word_100654A62[(unsigned __int8)onig_codes_byte_at((__int64)a1, 1)];
  v4 = v3 + word_100654A62[(unsigned __int8)onig_codes_byte_at((__int64)a1, 0)] + v2;
  if ( v4 > 0x736 )
    return 0xFFFFFFFFLL;
  v5 = (unsigned int)word_100653BF4[v4];
  if ( (v5 & 0x80000000) != 0 || (unsigned int)onig_codes_cmp(a1, (int *)&OnigUnicodeFolds1[word_100653BF4[v4]], 1) )
    return 0xFFFFFFFFLL;
  return v5;
}
