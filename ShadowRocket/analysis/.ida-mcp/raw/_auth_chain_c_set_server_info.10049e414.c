// _auth_chain_c_set_server_info @ 0x10049e414
void __fastcall auth_chain_c_set_server_info(__int64 a1, __int64 a2)
{
  __int128 v3; // q0
  __int128 v4; // q1
  __int128 v5; // q2
  __int64 v6; // x22
  _QWORD *v7; // x0
  unsigned __int64 v8; // x23
  unsigned __int64 v9; // x21
  size_t v10; // x19
  _QWORD *v11; // x20
  _DWORD *v12; // x0
  __int64 v13; // x8
  unsigned __int64 v14; // x11
  unsigned __int64 v15; // x12
  unsigned __int64 v16; // [xsp+0h] [xbp-40h] BYREF
  unsigned __int64 v17; // [xsp+8h] [xbp-38h]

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
  v16 = 0;
  v17 = 0;
  shift128plus_init_from_bin((__int64)&v16, *(_QWORD *)(a2 + 40), *(unsigned __int16 *)(a2 + 58));
  v8 = v17;
  v9 = (v17 >> 26) ^ ((v16 ^ (v16 << 23)) >> 17) ^ v17 ^ v16 ^ (v16 << 23);
  v10 = (v9 + v17) % 0x18 + 12;
  v11 = malloc(0x10u);
  v12 = malloc(4 * v10);
  v13 = 0;
  v11[1] = v12;
  *(_DWORD *)v11 = v10;
  *((_DWORD *)v11 + 1) = v10;
  *(_QWORD *)(v6 + 224) = v11;
  do
  {
    v14 = v9;
    v9 ^= (v9 >> 26) ^ ((v8 ^ (v8 << 23)) >> 17) ^ v8 ^ (v8 << 23);
    v15 = (v9 + v14) % 0x924;
    if ( v15 >= 0x7F8 )
      v15 -= 2040LL;
    if ( v15 >= 0x5A0 )
      LODWORD(v15) = v15 - 1440;
    v12[v13++] = v15;
    v8 = v14;
  }
  while ( v10 != v13 );
  v16 = v14;
  v17 = v9;
  qsort(v12, v10, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
}
