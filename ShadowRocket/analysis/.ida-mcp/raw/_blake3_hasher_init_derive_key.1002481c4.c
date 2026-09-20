// _blake3_hasher_init_derive_key @ 0x1002481c4
double __fastcall blake3_hasher_init_derive_key(__int64 a1, char *a2)
{
  size_t v4; // x2
  __int64 v5; // x3
  __int64 v6; // x4
  __int64 v7; // x5
  __int64 v8; // x6
  __int64 v9; // x7

  v4 = strlen(a2);
  return blake3_hasher_init_derive_key_raw(a1, a2, v4, v5, v6, v7, v8, v9);
}
