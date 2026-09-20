// _auth_chain_d_set_server_info @ 0x10049e56c
void __fastcall auth_chain_d_set_server_info(__int64 a1, __int64 a2)
{
  __int128 v4; // q0
  __int128 v5; // q1
  __int128 v6; // q2
  __int64 v7; // x22
  _QWORD *v8; // x0
  __int64 v9; // x24
  unsigned __int64 v10; // x23
  size_t v11; // x20
  _QWORD *v12; // x21
  _DWORD *v13; // x0
  __int64 v14; // x8
  __int64 v15; // x11
  unsigned __int64 v16; // x12
  void **v17; // x8
  size_t v18; // x1
  __int64 v19; // [xsp+0h] [xbp-40h] BYREF
  unsigned __int64 v20; // [xsp+8h] [xbp-38h]

  *(_OWORD *)a1 = *(_OWORD *)a2;
  v4 = *(_OWORD *)(a2 + 16);
  v5 = *(_OWORD *)(a2 + 32);
  v6 = *(_OWORD *)(a2 + 48);
  *(_QWORD *)(a1 + 64) = *(_QWORD *)(a2 + 64);
  *(_OWORD *)(a1 + 32) = v5;
  *(_OWORD *)(a1 + 48) = v6;
  *(_OWORD *)(a1 + 16) = v4;
  v7 = *(_QWORD *)(a1 + 72);
  v8 = *(_QWORD **)(v7 + 224);
  if ( v8 )
  {
    auth_chain_size_free(v8);
    *(_QWORD *)(v7 + 224) = 0;
  }
  v19 = 0;
  v20 = 0;
  shift128plus_init_from_bin((__int64)&v19, *(_QWORD *)(a2 + 40), *(unsigned __int16 *)(a2 + 58));
  v9 = v20;
  v10 = (v20 >> 26) ^ ((v19 ^ (unsigned __int64)(v19 << 23)) >> 17) ^ v20 ^ v19 ^ (v19 << 23);
  v11 = (v10 + v20) % 0x18 + 12;
  v12 = malloc(0x10u);
  v13 = malloc(4 * v11);
  v14 = 0;
  v12[1] = v13;
  *(_DWORD *)v12 = v11;
  *((_DWORD *)v12 + 1) = v11;
  *(_QWORD *)(v7 + 224) = v12;
  do
  {
    v15 = v10;
    v10 ^= (v10 >> 26) ^ ((v9 ^ (unsigned __int64)(v9 << 23)) >> 17) ^ v9 ^ (v9 << 23);
    v16 = (v10 + v15) % 0x924;
    if ( v16 >= 0x7F8 )
      v16 -= 2040LL;
    if ( v16 >= 0x5A0 )
      LODWORD(v16) = v16 - 1440;
    v13[v14++] = v16;
    v9 = v15;
  }
  while ( v11 != v14 );
  v19 = v15;
  v20 = v10;
  qsort(v13, v11, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
  auth_chain_d_check_and_patch_data_size(a1, &v19);
  v17 = *(void ***)(v7 + 224);
  v18 = *(int *)v17;
  if ( v11 != v18 )
    qsort(v17[1], v18, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
}
