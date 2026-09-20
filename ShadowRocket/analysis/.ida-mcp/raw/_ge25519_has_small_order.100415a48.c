// _ge25519_has_small_order @ 0x100415a48
__int64 __fastcall ge25519_has_small_order(__int64 a1)
{
  __int64 v1; // x8
  char *v2; // x10
  __int64 v3; // x11
  char v4; // w12
  char *v5; // x13
  char v6; // t1
  __int64 v7; // x8
  char v8; // w9
  char *v9; // x10
  char v10; // t1
  __int64 v11; // x9
  unsigned int v12; // w8
  unsigned __int8 v14[8]; // [xsp+8h] [xbp-8h] BYREF

  v1 = 0;
  memset(v14, 0, 7);
  v2 = (char *)&unk_10065B800;
  do
  {
    v3 = 0;
    v4 = *(_BYTE *)(a1 + v1);
    v5 = v2;
    do
    {
      v6 = *v5;
      v5 += 32;
      v14[v3++] |= v6 ^ v4;
    }
    while ( v3 != 7 );
    ++v1;
    ++v2;
  }
  while ( v1 != 31 );
  v7 = 0;
  v8 = *(_BYTE *)(a1 + 31) & 0x7F;
  v9 = (char *)&unk_10065B81F;
  do
  {
    v10 = *v9;
    v9 += 32;
    v14[v7++] |= v8 ^ v10;
  }
  while ( v7 != 7 );
  v11 = 0;
  v12 = 0;
  do
    v12 |= v14[v11++] - 1;
  while ( v11 != 7 );
  return (v12 >> 8) & 1;
}
