// _crypto_secretbox_xchacha20poly1305_open_detached @ 0x100418198
__int64 __fastcall crypto_secretbox_xchacha20poly1305_open_detached(
        char *a1,
        char *a2,
        __int64 a3,
        size_t a4,
        int *a5,
        int *a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v12; // x19
  size_t v13; // x23
  __int64 v15; // [xsp+0h] [xbp-A0h]
  __int64 v16[4]; // [xsp+8h] [xbp-98h] BYREF
  _BYTE v17[32]; // [xsp+28h] [xbp-78h] BYREF
  _BYTE v18[32]; // [xsp+48h] [xbp-58h] BYREF

  crypto_core_hchacha20((int *)v16, a5, a6, 0, (__int64)a5, (__int64)a6, a7, a8, v15, v16[0], v16[1], v16[2]);
  crypto_stream_chacha20(v17, 32, a5 + 4, v16);
  if ( !(unsigned int)crypto_onetimeauth_poly1305_verify() )
  {
    if ( !a1 )
      return 0;
    if ( (a2 <= a1 || a2 - a1 >= a4) && (a1 <= a2 || a1 - a2 >= a4) )
    {
      if ( a4 >= 0x20 )
        v13 = 32;
      else
        v13 = a4;
      if ( !a4 )
      {
        crypto_stream_chacha20_xor(v17, v17, 32, a5 + 4, v16);
LABEL_14:
        v12 = 0;
        goto LABEL_15;
      }
    }
    else
    {
      memmove(a1, a2, a4);
      if ( a4 >= 0x20 )
        v13 = 32;
      else
        v13 = a4;
      a2 = a1;
    }
    memcpy(v18, a2, v13);
    crypto_stream_chacha20_xor(v17, v17, v13 + 32, a5 + 4, v16);
    memcpy(a1, v18, v13);
    if ( a4 >= 0x21 )
      crypto_stream_chacha20_xor_ic(&a1[v13], &a2[v13], a4 - v13, a5 + 4, 1, v16);
    goto LABEL_14;
  }
  v12 = 0xFFFFFFFFLL;
LABEL_15:
  sodium_memzero(v16, 0x20u);
  return v12;
}
