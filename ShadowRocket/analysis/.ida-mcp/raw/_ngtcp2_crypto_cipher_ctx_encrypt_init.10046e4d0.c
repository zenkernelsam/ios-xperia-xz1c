// _ngtcp2_crypto_cipher_ctx_encrypt_init @ 0x10046e4d0
__int64 __fastcall ngtcp2_crypto_cipher_ctx_encrypt_init(int **a1, int **a2, _OWORD *a3)
{
  int *v5; // x22
  char *v6; // x0
  int *v7; // x20
  int v8; // w8
  char *v9; // x2
  _OWORD *v10; // x0
  __int64 v11; // x1
  __int128 v13; // q1

  v5 = *a2;
  v6 = (char *)malloc(0xF8u);
  if ( !v6 )
    return 0xFFFFFFFFLL;
  v7 = (int *)v6;
  v8 = *v5;
  if ( *v5 == 2 )
  {
    v13 = a3[1];
    *(_OWORD *)(v6 + 4) = *a3;
    *(_OWORD *)(v6 + 20) = v13;
  }
  else
  {
    if ( v8 == 1 )
    {
      v9 = v6 + 4;
      v10 = a3;
      v11 = 256;
    }
    else
    {
      if ( v8 )
        sub_100527718();
      v9 = v6 + 4;
      v10 = a3;
      v11 = 128;
    }
    if ( (unsigned int)sub_100294EE8(v10, v11, v9) )
    {
      free(v7);
      return 0xFFFFFFFFLL;
    }
  }
  *v7 = *v5;
  *a1 = v7;
  return 0;
}
