// _crypto_kx_client_session_keys @ 0x1004133c4 size=0x140
__int64 __fastcall crypto_kx_client_session_keys(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 v5; // x21
  __int64 v6; // x22
  __int64 v7; // x4
  __int64 v8; // x5
  __int64 v9; // x6
  __int64 v10; // x7
  __int64 i; // x8
  __int64 v13; // [xsp+0h] [xbp-270h]
  _BYTE v14[64]; // [xsp+20h] [xbp-250h] BYREF
  _BYTE v15[32]; // [xsp+60h] [xbp-210h] BYREF
  _BYTE v16[440]; // [xsp+80h] [xbp-1F0h] BYREF

  if ( a1 )
    v5 = a1;
  else
    v5 = a2;
  if ( a2 )
    v6 = a2;
  else
    v6 = a1;
  if ( !v5 )
    sodium_misuse();
  if ( (unsigned int)crypto_scalarmult((__int64)v15, a4, a5) )
    return 0xFFFFFFFFLL;
  crypto_generichash_init((__int64)v16, 0, 0, 64, v7, v8, v9, v10, v13);
  crypto_generichash_update();
  sodium_memzero(v15, 0x20u);
  crypto_generichash_update();
  crypto_generichash_update();
  crypto_generichash_final((__int64)v16, (__int64)v14, 0x40u);
  sodium_memzero(v16, 0x180u);
  for ( i = 0; i != 32; ++i )
  {
    *(_BYTE *)(v5 + i) = v14[i];
    *(_BYTE *)(v6 + i) = v14[i + 32];
  }
  sodium_memzero(v14, 0x40u);
  return 0;
}