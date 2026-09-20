// _auth_chain_b_set_server_info @ 0x10049e1e4
void __fastcall auth_chain_b_set_server_info(__int64 a1, __int64 a2)
{
  __int128 v3; // q0
  __int128 v4; // q1
  __int128 v5; // q2
  __int64 v6; // x22
  _QWORD *v7; // x0
  _QWORD *v8; // x0
  unsigned __int64 v9; // x25
  unsigned __int64 v10; // x24
  char v11; // w23
  size_t v12; // x19
  _QWORD *v13; // x20
  char *v14; // x0
  __int64 v15; // x8
  unsigned __int64 v16; // x11
  unsigned __int64 v17; // x12
  unsigned __int64 v18; // x25
  unsigned __int64 v19; // x24
  char v20; // w26
  size_t v21; // x19
  _QWORD *v22; // x20
  char *v23; // x0
  __int64 v24; // x8
  unsigned __int64 v25; // x11
  unsigned __int64 v26; // x12
  unsigned __int64 v27; // [xsp+0h] [xbp-50h] BYREF
  unsigned __int64 v28; // [xsp+8h] [xbp-48h]

  *(_OWORD *)a1 = *(_OWORD *)a2;
  v3 = *(_OWORD *)(a2 + 16);
  v4 = *(_OWORD *)(a2 + 32);
  v5 = *(_OWORD *)(a2 + 48);
  *(_QWORD *)(a1 + 64) = *(_QWORD *)(a2 + 64);
  *(_OWORD *)(a1 + 32) = v4;
  *(_OWORD *)(a1 + 48) = v5;
  *(_OWORD *)(a1 + 16) = v3;
  v6 = *(_QWORD *)(a1 + 72);
  v7 = *(_QWORD **)(v6 + 224);
  if ( v7 )
  {
    auth_chain_size_free(v7);
    *(_QWORD *)(v6 + 224) = 0;
  }
  v8 = *(_QWORD **)(v6 + 232);
  if ( v8 )
  {
    auth_chain_size_free(v8);
    *(_QWORD *)(v6 + 232) = 0;
  }
  v27 = 0;
  v28 = 0;
  shift128plus_init_from_bin((__int64)&v27, *(_QWORD *)(a2 + 40), *(unsigned __int16 *)(a2 + 58));
  v9 = v28;
  v10 = (v28 >> 26) ^ ((v27 ^ (v27 << 23)) >> 17) ^ v28 ^ v27 ^ (v27 << 23);
  v11 = ((v28 >> 26) ^ ((v27 ^ (v27 << 23)) >> 17) ^ v28 ^ v27) + v28;
  v12 = (((_DWORD)v10 + (_DWORD)v28) & 7u) + 4;
  v13 = malloc(0x10u);
  v14 = (char *)malloc((unsigned int)(4 * v12));
  v15 = 0;
  v13[1] = v14;
  *(_DWORD *)v13 = v12;
  *((_DWORD *)v13 + 1) = v12;
  *(_QWORD *)(v6 + 224) = v13;
  do
  {
    v16 = v10;
    v10 ^= (v10 >> 26) ^ ((v9 ^ (v9 << 23)) >> 17) ^ v9 ^ (v9 << 23);
    v17 = (v10 + v16) % 0x924;
    if ( v17 >= 0x7F8 )
      v17 -= 2040LL;
    if ( v17 >= 0x5A0 )
      LODWORD(v17) = v17 - 1440;
    *(_DWORD *)&v14[v15] = v17;
    v15 += 4;
    v9 = v16;
  }
  while ( 4LL * (v11 & 7) + 16 != v15 );
  v27 = v16;
  v28 = v10;
  qsort(v14, v12, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
  v18 = v28;
  v19 = (v28 >> 26) ^ ((v27 ^ (v27 << 23)) >> 17) ^ v28 ^ v27 ^ (v27 << 23);
  v20 = ((v28 >> 26) ^ ((v27 ^ (v27 << 23)) >> 17) ^ v28 ^ v27) + v28;
  v21 = (((_DWORD)v19 + (_DWORD)v28) & 0xFu) + 8;
  v22 = malloc(0x10u);
  v23 = (char *)malloc((unsigned int)(4 * v21));
  v24 = 0;
  v22[1] = v23;
  *(_DWORD *)v22 = v21;
  *((_DWORD *)v22 + 1) = v21;
  *(_QWORD *)(v6 + 232) = v22;
  do
  {
    v25 = v19;
    v19 ^= (v19 >> 26) ^ ((v18 ^ (v18 << 23)) >> 17) ^ v18 ^ (v18 << 23);
    v26 = (v19 + v25) % 0x924;
    if ( v26 >= 0x7F8 )
      v26 -= 2040LL;
    if ( v26 >= 0x5A0 )
      LODWORD(v26) = v26 - 1440;
    *(_DWORD *)&v23[v24] = v26;
    v24 += 4;
    v18 = v25;
  }
  while ( 4LL * (v20 & 0xF) + 32 != v24 );
  v27 = v25;
  v28 = v19;
  qsort(v23, v21, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
}
