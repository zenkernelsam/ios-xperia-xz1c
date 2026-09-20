// _crypto_secretbox_xchacha20poly1305_detached @ 0x100417fdc
__int64 __fastcall crypto_secretbox_xchacha20poly1305_detached(
        char *a1,
        __int64 a2,
        char *a3,
        size_t a4,
        int *a5,
        int *a6,
        __int64 a7,
        __int64 a8)
{
  _BOOL4 v12; // w25
  size_t v13; // x24
  char v14; // w26
  __int64 v16[4]; // [xsp+0h] [xbp-1C0h] BYREF
  __int128 v17; // [xsp+20h] [xbp-1A0h] BYREF
  __int128 v18; // [xsp+30h] [xbp-190h]
  _BYTE v19[32]; // [xsp+40h] [xbp-180h] BYREF
  _BYTE v20[264]; // [xsp+60h] [xbp-160h] BYREF

  crypto_core_hchacha20((int *)v16, a5, a6, 0, (__int64)a5, (__int64)a6, a7, a8, v16[0], v16[1], v16[2], v16[3]);
  if ( a1 > a3 && a1 - a3 < a4 || a3 > a1 && a3 - a1 < a4 )
  {
    memmove(a1, a3, a4);
    v17 = 0u;
    v18 = 0u;
    v12 = a4 > 0x20;
    if ( a4 >= 0x20 )
      v13 = 32;
    else
      v13 = a4;
    a3 = a1;
LABEL_9:
    memcpy(v19, a3, v13);
    v14 = 0;
    goto LABEL_10;
  }
  v17 = 0u;
  v18 = 0u;
  v12 = a4 > 0x20;
  if ( a4 >= 0x20 )
    v13 = 32;
  else
    v13 = a4;
  if ( a4 )
    goto LABEL_9;
  v14 = 1;
LABEL_10:
  crypto_stream_chacha20_xor(&v17, &v17, v13 + 32, a5 + 4, v16);
  crypto_onetimeauth_poly1305_init();
  if ( (v14 & 1) == 0 )
    memcpy(a1, v19, v13);
  sodium_memzero(&v17, 0x40u);
  if ( v12 )
    crypto_stream_chacha20_xor_ic(&a1[v13], &a3[v13], a4 - v13, a5 + 4, 1, v16);
  sodium_memzero(v16, 0x20u);
  crypto_onetimeauth_poly1305_update();
  crypto_onetimeauth_poly1305_final();
  sodium_memzero(v20, 0x100u);
  return 0;
}
