// _ngtcp2_ppe_final @ 0x1004910d0
__int64 __fastcall ngtcp2_ppe_final(char **a1, _QWORD *a2)
{
  char *v2; // x21
  char *v5; // x9
  char *v6; // x10
  char *v7; // x22
  signed __int64 v8; // x23
  char *v9; // x9
  char *v10; // x8
  int v12; // w9
  char v13; // w11
  unsigned __int64 v14; // x9
  char *v15; // x8
  _BYTE v16[16]; // [xsp+8h] [xbp-48h] BYREF

  v2 = a1[4];
  if ( !*((_QWORD *)v2 + 5) )
    sub_10052B520();
  if ( !*((_QWORD *)v2 + 7) )
    sub_10052B4F8();
  v6 = a1[6];
  v5 = a1[7];
  v7 = &v6[(_QWORD)*a1];
  v8 = a1[3] - &a1[2][(_QWORD)v6];
  if ( v5 )
    ngtcp2_put_uvarint30(&v5[(_QWORD)*a1], (unsigned __int16)(*((_WORD *)a1 + 36) + v8 + *((_DWORD *)v2 + 2)));
  ngtcp2_crypto_create_nonce(
    (char *)a1 + 88,
    *(const void **)(*((_QWORD *)v2 + 3) + 24LL),
    *(_QWORD *)(*((_QWORD *)v2 + 3) + 32LL),
    (unsigned __int64)a1[10]);
  if ( (*((unsigned int (__fastcall **)(char *, char *, __int64, char *, signed __int64, char **, _QWORD, _QWORD, char *))v2
        + 5))(
         v7,
         v2,
         *((_QWORD *)v2 + 3) + 16LL,
         v7,
         v8,
         a1 + 11,
         *(_QWORD *)(*((_QWORD *)v2 + 3) + 32LL),
         *a1,
         a1[6]) )
  {
    return -502;
  }
  v9 = &v7[v8 + *((_QWORD *)v2 + 1)];
  a1[3] = v9;
  v10 = a1[8];
  if ( (unsigned __int64)(v10 + 20) > v9 - a1[2] )
    sub_10052B4D0();
  if ( (*((unsigned int (__fastcall **)(_BYTE *, char *, char *, char *))v2 + 7))(
         v16,
         v2 + 16,
         v2 + 32,
         &v10[(_QWORD)*a1 + 4]) )
  {
    return -502;
  }
  v12 = **a1;
  if ( v12 >= 0 )
    v13 = 31;
  else
    v13 = 15;
  **a1 = v13 & v16[0] ^ v12;
  if ( a1[9] )
  {
    v14 = 0;
    v15 = &a1[8][(_QWORD)*a1];
    do
    {
      v15[v14] ^= v16[v14 + 1];
      ++v14;
    }
    while ( v14 < (unsigned __int64)a1[9] );
  }
  if ( a2 )
    *a2 = *a1;
  return a1[3] - a1[2];
}
