// _auth_chain_b_get_rand_len @ 0x10049eb14
__int64 __fastcall auth_chain_b_get_rand_len(__int64 a1, __int64 a2, int a3, unsigned __int64 *a4, __int64 a5)
{
  __int64 v10; // x10
  int v11; // w8
  int v12; // w12
  signed int v13; // w14
  signed int v14; // w11
  unsigned int v15; // w15
  unsigned __int64 v16; // x11
  unsigned __int64 v17; // x9
  int v18; // w13
  int v19; // w12
  signed int v20; // w14
  signed int v21; // w16
  unsigned int v22; // w17
  unsigned __int64 v23; // x11
  unsigned __int64 v24; // x8
  unsigned __int64 v25; // x8
  int v26; // w9
  unsigned __int64 v27; // x8
  unsigned __int64 v28; // x9
  int v29; // w10

  if ( a3 > 1439 )
    return 0;
  shift128plus_init_from_bin_datalen(a4, a5, 16, a3);
  v10 = *(_QWORD *)(a1 + 224);
  v11 = *(unsigned __int16 *)(a2 + 62) + a3;
  v12 = *(_DWORD *)v10;
  if ( *(int *)v10 < 1 )
  {
    v13 = 0;
  }
  else
  {
    v13 = 0;
    v14 = *(_DWORD *)v10;
    do
    {
      v15 = (unsigned int)(v13 + v14) >> 1;
      if ( *(_DWORD *)(*(_QWORD *)(v10 + 8) + 4LL * v15) >= v11 )
        v14 = (unsigned int)(v13 + v14) >> 1;
      else
        v13 = v15 + 1;
    }
    while ( v13 < v14 );
  }
  v16 = a4[1];
  v17 = (v16 >> 26) ^ ((*a4 ^ (*a4 << 23)) >> 17) ^ v16 ^ *a4 ^ (*a4 << 23);
  *a4 = v16;
  a4[1] = v17;
  v18 = v13 + (v17 + v16) % v12;
  if ( v18 < v12 )
    return (unsigned int)(*(_DWORD *)(*(_QWORD *)(v10 + 8) + 4LL * v18) - v11);
  v10 = *(_QWORD *)(a1 + 232);
  v19 = *(_DWORD *)v10;
  if ( *(int *)v10 < 1 )
  {
    v20 = 0;
  }
  else
  {
    v20 = 0;
    v21 = *(_DWORD *)v10;
    do
    {
      v22 = (unsigned int)(v20 + v21) >> 1;
      if ( *(_DWORD *)(*(_QWORD *)(v10 + 8) + 4LL * v22) >= v11 )
        v21 = (unsigned int)(v20 + v21) >> 1;
      else
        v20 = v22 + 1;
    }
    while ( v20 < v21 );
  }
  v23 = ((v16 ^ (v16 << 23)) >> 17) ^ (v17 >> 26) ^ v16 ^ (v16 << 23) ^ v17;
  *a4 = v17;
  a4[1] = v23;
  v18 = v20 + (v23 + v17) % v19;
  if ( v18 < v19 )
    return (unsigned int)(*(_DWORD *)(*(_QWORD *)(v10 + 8) + 4LL * v18) - v11);
  if ( v18 < v19 + v20 - 1 )
    return 0;
  v24 = ((v17 ^ (v17 << 23)) >> 17) ^ (v23 >> 26) ^ v17 ^ (v17 << 23) ^ v23;
  if ( a3 >= 1301 )
  {
    *a4 = v23;
    a4[1] = v24;
    v25 = v24 + v23;
    v26 = -31 * (v25 / 0x1F);
    return (unsigned int)(v25 + v26);
  }
  if ( a3 >= 901 )
  {
    *a4 = v23;
    a4[1] = v24;
    v25 = v24 + v23;
    v26 = -127 * (v25 / 0x7F);
    return (unsigned int)(v25 + v26);
  }
  *a4 = v23;
  a4[1] = v24;
  v27 = v24 + v23;
  if ( a3 < 401 )
  {
    v28 = v27 / 0x3FD;
    v29 = 1021;
  }
  else
  {
    v28 = v27 / 0x209;
    v29 = 521;
  }
  return (unsigned int)(v27 - v28 * v29);
}
