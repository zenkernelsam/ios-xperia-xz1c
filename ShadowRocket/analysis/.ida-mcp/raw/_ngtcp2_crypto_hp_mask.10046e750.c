// _ngtcp2_crypto_hp_mask @ 0x10046e750
__int64 __fastcall ngtcp2_crypto_hp_mask(__int64 a1, __int64 a2, unsigned int **a3, unsigned int *a4)
{
  unsigned int *v4; // x9
  unsigned int v5; // w10

  v4 = *a3;
  v5 = **a3;
  if ( v5 >= 2 )
  {
    if ( v5 != 2 )
      sub_100527740();
    sub_1002AC010(a1, &unk_10066F9B0, 16, v4 + 1, a4 + 1, *a4);
  }
  else
  {
    sub_100250754(a4, a1, v4 + 1, 1);
  }
  return 0;
}
