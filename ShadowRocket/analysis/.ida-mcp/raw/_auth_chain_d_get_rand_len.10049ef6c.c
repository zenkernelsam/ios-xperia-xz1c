// _auth_chain_d_get_rand_len @ 0x10049ef6c
__int64 __fastcall auth_chain_d_get_rand_len(__int64 a1, __int64 a2, int a3, unsigned __int64 *a4, __int64 a5)
{
  int v5; // w21
  __int64 v8; // x8
  int v9; // w9
  __int64 v10; // x8
  unsigned int v11; // w10
  signed int v12; // w11
  unsigned int v13; // w12
  unsigned __int64 v15; // x12
  unsigned __int64 v16; // x11

  v5 = *(unsigned __int16 *)(a2 + 62) + a3;
  if ( v5 >= *(_DWORD *)(*(_QWORD *)(*(_QWORD *)(a1 + 224) + 8LL) + 4LL * **(int **)(a1 + 224) - 4) )
    return 0;
  shift128plus_init_from_bin_datalen(a4, a5, 16, a3);
  v8 = *(_QWORD *)(a1 + 224);
  v9 = *(_DWORD *)v8;
  v10 = *(_QWORD *)(v8 + 8);
  if ( v9 < 1 )
  {
    v11 = 0;
  }
  else
  {
    v11 = 0;
    v12 = v9;
    do
    {
      v13 = (v11 + v12) >> 1;
      if ( *(_DWORD *)(v10 + 4LL * v13) >= v5 )
        v12 = (v11 + v12) >> 1;
      else
        v11 = v13 + 1;
    }
    while ( (int)v11 < v12 );
  }
  v15 = a4[1];
  v16 = (v15 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v15 ^ *a4 ^ (*a4 << 23);
  *a4 = v15;
  a4[1] = v16;
  return (unsigned int)(*(_DWORD *)(v10 + 4 * ((v16 + v15) % (int)(v9 - v11)) + 4LL * v11) - v5);
}
