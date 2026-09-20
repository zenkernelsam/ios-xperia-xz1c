// _argon2_initialize @ 0x10040e0d4
__int64 __fastcall argon2_initialize(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  void *v5; // x0
  __int64 v6; // x21
  _QWORD *v7; // x0
  size_t v8; // x21
  void *v9; // x0
  __int64 v10; // x4
  __int64 v11; // x5
  __int64 v12; // x6
  __int64 v13; // x7
  unsigned int v14; // w21
  __int64 v15; // x8
  unsigned __int64 v16; // x9
  __int64 v17; // x8
  unsigned __int64 v18; // x9
  __int64 v19; // [xsp+0h] [xbp-4F0h]
  _BYTE v20[64]; // [xsp+38h] [xbp-4B8h] BYREF
  _DWORD v21[2]; // [xsp+78h] [xbp-478h] BYREF
  _BYTE v22[1080]; // [xsp+80h] [xbp-470h] BYREF

  result = 4294967271LL;
  if ( a1 && a2 )
  {
    v5 = malloc(8LL * *(unsigned int *)(a1 + 28));
    *(_QWORD *)(a1 + 8) = v5;
    if ( !v5 )
      return 4294967274LL;
    v6 = *(unsigned int *)(a1 + 24);
    if ( !(_DWORD)v6 || (v7 = malloc(0x18u), (*(_QWORD *)a1 = v7) == 0) )
    {
LABEL_8:
      sub_10040DE8C(a1, *(unsigned int *)(a2 + 92));
      return 4294967274LL;
    }
    v8 = v6 << 10;
    *v7 = 0;
    v7[1] = 0;
    v9 = mmap(0, v8, 3, 4098, -1, 0);
    if ( (unsigned __int64)v9 + 1 <= 1 )
    {
      free(*(void **)a1);
      *(_QWORD *)a1 = 0;
      goto LABEL_8;
    }
    **(_QWORD **)a1 = v9;
    *(_QWORD *)(*(_QWORD *)a1 + 8LL) = v9;
    *(_QWORD *)(*(_QWORD *)a1 + 16LL) = v8;
    crypto_generichash_blake2b_init((__int64)v22, 0, 0, 64, v10, v11, v12, v13, v19);
    crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    if ( *(_QWORD *)(a2 + 16) )
    {
      crypto_generichash_blake2b_update();
      if ( (*(_BYTE *)(a2 + 92) & 1) != 0 )
      {
        sodium_memzero(*(_QWORD *)(a2 + 16), *(unsigned int *)(a2 + 24));
        *(_DWORD *)(a2 + 24) = 0;
      }
    }
    crypto_generichash_blake2b_update();
    if ( *(_QWORD *)(a2 + 32) )
      crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_update();
    if ( *(_QWORD *)(a2 + 48) )
    {
      crypto_generichash_blake2b_update();
      if ( (*(_BYTE *)(a2 + 92) & 2) != 0 )
      {
        sodium_memzero(*(_QWORD *)(a2 + 48), *(unsigned int *)(a2 + 56));
        *(_DWORD *)(a2 + 56) = 0;
      }
    }
    crypto_generichash_blake2b_update();
    if ( *(_QWORD *)(a2 + 64) )
      crypto_generichash_blake2b_update();
    crypto_generichash_blake2b_final((__int64)v22, (__int64)v20, 0x40u);
    sodium_memzero((__int64)v21, 8u);
    if ( *(_DWORD *)(a1 + 36) )
    {
      v14 = 0;
      do
      {
        v21[0] = 0;
        v21[1] = v14;
        blake2b_long(v22, 1024, v20, 72);
        v15 = 0;
        v16 = *(_QWORD *)(*(_QWORD *)a1 + 8LL) + ((unsigned __int64)(*(_DWORD *)(a1 + 32) * v14) << 10);
        do
        {
          *(_QWORD *)(v16 + v15) = *(_QWORD *)&v22[v15];
          v15 += 8;
        }
        while ( v15 != 1024 );
        v21[0] = 1;
        blake2b_long(v22, 1024, v20, 72);
        v17 = 0;
        v18 = *(_QWORD *)(*(_QWORD *)a1 + 8LL) + ((unsigned __int64)(*(_DWORD *)(a1 + 32) * v14 + 1) << 10);
        do
        {
          *(_QWORD *)(v18 + v17) = *(_QWORD *)&v22[v17];
          v17 += 8;
        }
        while ( v17 != 1024 );
        ++v14;
      }
      while ( v14 < *(_DWORD *)(a1 + 36) );
    }
    sodium_memzero((__int64)v22, 0x400u);
    sodium_memzero((__int64)v20, 0x48u);
    return 0;
  }
  return result;
}
