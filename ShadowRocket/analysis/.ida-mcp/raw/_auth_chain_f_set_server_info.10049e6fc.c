// _auth_chain_f_set_server_info @ 0x10049e6fc
void __fastcall auth_chain_f_set_server_info(__int64 a1, __int64 a2)
{
  __int128 v4; // q0
  __int128 v5; // q1
  __int128 v6; // q2
  __int64 v7; // x24
  _QWORD *v8; // x0
  unsigned __int64 v9; // x22
  char *v10; // x0
  char *v11; // x0
  const char *v12; // x20
  char *v13; // x0
  __int64 v14; // x0
  int8x8_t *v16; // x20
  uint64x2_t v17; // q0
  size_t v18; // x22
  int8x8_t *v19; // x23
  unsigned __int64 v20; // x25
  unsigned __int64 v21; // x23
  size_t v22; // x21
  _QWORD *v23; // x22
  _DWORD *v24; // x0
  __int64 v25; // x8
  char *v26; // x11
  unsigned __int64 v27; // x12
  void **v28; // x8
  size_t v29; // x1
  unsigned __int64 v30; // [xsp+0h] [xbp-50h] BYREF
  unsigned __int64 v31; // [xsp+8h] [xbp-48h]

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
  v9 = 86400;
  v10 = *(char **)(a2 + 8);
  if ( v10 )
  {
    if ( *v10 )
    {
      v11 = strchr(v10, 35);
      if ( v11 )
      {
        v12 = v11 + 1;
        if ( v11[1] )
        {
          v13 = strchr(v11 + 1, 35);
          v30 = (unsigned __int64)v13;
          if ( !v13 )
          {
            v13 = (char *)&v12[strlen(v12)];
            v30 = (unsigned __int64)v13;
          }
          if ( (unsigned __int64)(v13 - v12) >= 3 )
          {
            v14 = strtoll(v12, (char **)&v30, 0);
            if ( (unsigned __int64)(v14 - 1) < 0x7FFFFFFFFFFFFFFELL && (v14 & 0x7FFFFFFFFFFFFFFFLL) != 0 )
              v9 = v14;
          }
        }
      }
    }
  }
  v16 = (int8x8_t *)malloc(8u);
  v17 = (uint64x2_t)vdupq_n_s64(time(0) / v9);
  *v16 = vmovn_s16(
           vuzp1q_s16(
             (int16x8_t)vuzp1q_s32(
                          (int32x4_t)vshlq_u64(v17, (uint64x2_t)xmmword_10060C9C0),
                          (int32x4_t)vshlq_u64(v17, (uint64x2_t)xmmword_10060C9B0)),
             (int16x8_t)vuzp1q_s32(
                          (int32x4_t)vshlq_u64(v17, (uint64x2_t)xmmword_10060C9E0),
                          (int32x4_t)vshlq_u64(v17, (uint64x2_t)xmmword_10060C9D0))));
  v18 = *(unsigned __int16 *)(a2 + 58);
  v19 = (int8x8_t *)malloc(v18);
  memcpy(v19, *(const void **)(a2 + 40), v18);
  *v19 = veor_s8(*v19, *v16);
  v30 = 0;
  v31 = 0;
  shift128plus_init_from_bin((__int64)&v30, (__int64)v19, 16);
  free(v19);
  v20 = v31;
  v21 = (v31 >> 26) ^ ((v30 ^ (v30 << 23)) >> 17) ^ v31 ^ v30 ^ (v30 << 23);
  v22 = (v21 + v31) % 0x18 + 12;
  v23 = malloc(0x10u);
  v24 = malloc(0x100u);
  v25 = 0;
  v23[1] = v24;
  *((_DWORD *)v23 + 1) = 64;
  *(_QWORD *)(v7 + 224) = v23;
  do
  {
    v26 = (char *)v21;
    v21 ^= (v21 >> 26) ^ ((v20 ^ (v20 << 23)) >> 17) ^ v20 ^ (v20 << 23);
    v27 = (unsigned __int64)&v26[v21] % 0x924;
    if ( v27 >= 0x7F8 )
      v27 -= 2040LL;
    if ( v27 >= 0x5A0 )
      LODWORD(v27) = v27 - 1440;
    v24[v25++] = v27;
    v20 = (unsigned __int64)v26;
  }
  while ( v22 != v25 );
  v30 = (unsigned __int64)v26;
  v31 = v21;
  *(_DWORD *)v23 = v22;
  qsort(v24, v22, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
  auth_chain_d_check_and_patch_data_size(a1, (__int64 *)&v30);
  v28 = *(void ***)(v7 + 224);
  v29 = *(int *)v28;
  if ( v22 != v29 )
    qsort(v28[1], v29, 4u, (int (__cdecl *)(const void *, const void *))auth_chain_size_cmp);
  free(v16);
}
