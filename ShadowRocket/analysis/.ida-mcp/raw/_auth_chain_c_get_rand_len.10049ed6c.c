// _auth_chain_c_get_rand_len @ 0x10049ed6c
__int64 __fastcall auth_chain_c_get_rand_len(__int64 a1, __int64 a2, int a3, unsigned __int64 *a4, __int64 a5)
{
  int v8; // w22
  int *v9; // x9
  __int64 v10; // x8
  __int64 v11; // x9
  unsigned int v12; // w10
  signed int v13; // w11
  unsigned int v14; // w12
  unsigned __int64 v16; // x9
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x8
  int v19; // w9
  unsigned __int64 v20; // x12
  unsigned __int64 v21; // x11
  unsigned __int64 v22; // x9
  unsigned __int64 v23; // x8
  unsigned __int64 v24; // x9
  unsigned __int64 v25; // x8
  unsigned __int64 v26; // x8
  unsigned int v27; // w9
  unsigned int v28; // w8

  v8 = *(unsigned __int16 *)(a2 + 62) + a3;
  shift128plus_init_from_bin_datalen(a4, a5, 16, a3);
  v9 = *(int **)(a1 + 224);
  v10 = *((_QWORD *)v9 + 1);
  v11 = *v9;
  if ( v8 >= *(_DWORD *)(v10 + 4 * v11 - 4) )
  {
    if ( a3 > 1440 )
      return 0;
    if ( a3 < 1301 )
    {
      if ( a3 < 901 )
      {
        v24 = a4[1];
        v25 = (v24 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v24 ^ *a4 ^ (*a4 << 23);
        *a4 = v24;
        a4[1] = v25;
        v26 = v25 + v24;
        v27 = v26 % 0x3FD;
        v28 = v26 % 0x209;
        if ( a3 >= 401 )
          return v28;
        else
          return v27;
      }
      v22 = a4[1];
      v23 = (v22 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v22 ^ *a4 ^ (*a4 << 23);
      *a4 = v22;
      a4[1] = v23;
      v18 = v23 + v22;
      v19 = -127 * (v18 / 0x7F);
    }
    else
    {
      v16 = a4[1];
      v17 = (v16 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v16 ^ *a4 ^ (*a4 << 23);
      *a4 = v16;
      a4[1] = v17;
      v18 = v17 + v16;
      v19 = -31 * (v18 / 0x1F);
    }
    return (unsigned int)(v18 + v19);
  }
  if ( (int)v11 < 1 )
  {
    v12 = 0;
  }
  else
  {
    v12 = 0;
    v13 = v11;
    do
    {
      v14 = (v12 + v13) >> 1;
      if ( *(_DWORD *)(v10 + 4LL * v14) >= v8 )
        v13 = (v12 + v13) >> 1;
      else
        v12 = v14 + 1;
    }
    while ( (int)v12 < v13 );
  }
  v20 = a4[1];
  v21 = (v20 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v20 ^ *a4 ^ (*a4 << 23);
  *a4 = v20;
  a4[1] = v21;
  return (unsigned int)(*(_DWORD *)(v10 + 4 * ((v21 + v20) % (int)(v11 - v12)) + 4LL * v12) - v8);
}
