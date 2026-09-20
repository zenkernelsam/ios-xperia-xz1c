// _auth_chain_a_client_udp_pre_encrypt @ 0x10049fc90
size_t __fastcall auth_chain_a_client_udp_pre_encrypt(__int64 a1, void **a2, int a3, size_t *a4)
{
  __int64 v6; // x21
  char *v7; // x22
  unsigned __int8 *v8; // x0
  int v9; // w0
  const char *v10; // x27
  int v11; // w0
  size_t v12; // x28
  void *v13; // x26
  size_t v14; // x26
  void *v15; // x0
  unsigned __int64 v16; // x9
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x8
  size_t v19; // x25
  size_t v20; // x27
  size_t v21; // x20
  size_t v22; // x24
  size_t v23; // x0
  __int64 i; // x8
  char *v25; // x23
  void **v26; // x20
  void *v27; // x0
  size_t v28; // x1
  __int64 v30; // [xsp+0h] [xbp-1C0h] BYREF
  void **v31; // [xsp+8h] [xbp-1B8h]
  size_t *v32; // [xsp+10h] [xbp-1B0h]
  void *v33; // [xsp+18h] [xbp-1A8h]
  __int64 v34; // [xsp+20h] [xbp-1A0h] BYREF
  __int16 v35; // [xsp+2Dh] [xbp-193h] BYREF
  char v36; // [xsp+2Fh] [xbp-191h]
  __int64 v37[4]; // [xsp+30h] [xbp-190h] BYREF
  const char *v38[32]; // [xsp+50h] [xbp-170h] BYREF
  _BYTE v39[16]; // [xsp+150h] [xbp-70h] BYREF

  v32 = a4;
  v31 = a2;
  v33 = *a2;
  v6 = *(_QWORD *)(a1 + 72);
  v7 = (char *)&v30 - (((unsigned int)(a3 + 1024) + 15LL) & 0x1FFFFFFF0LL);
  if ( !*(_QWORD *)(v6 + 40) )
  {
    v8 = *(unsigned __int8 **)(a1 + 8);
    if ( !v8 || !*v8 )
      goto LABEL_6;
    v38[0] = 0;
    v9 = auth_server_param_parse(v8, v38);
    if ( v38[0] )
    {
      memintcopy_lt((_DWORD *)(v6 + 48), v9);
      v10 = v38[0];
      v11 = strlen(v38[0]);
      *(_DWORD *)(v6 + 52) = v11;
      v12 = v11;
      v13 = malloc(v11);
      *(_QWORD *)(v6 + 40) = v13;
      memcpy(v13, v10, v12);
      if ( v13 )
        goto LABEL_7;
      goto LABEL_6;
    }
    if ( !*(_QWORD *)(v6 + 40) )
    {
LABEL_6:
      arc4random_buf((void *)(v6 + 48), 4u);
      v14 = *(unsigned __int16 *)(a1 + 58);
      *(_DWORD *)(v6 + 52) = v14;
      v15 = malloc(v14);
      *(_QWORD *)(v6 + 40) = v15;
      memcpy(v15, *(const void **)(a1 + 40), v14);
    }
  }
LABEL_7:
  ss_md5_hmac_with_key((__int64)v39, (__int64)&v35, 3, *(_QWORD *)(a1 + 40), *(unsigned __int16 *)(a1 + 58));
  shift128plus_init_from_bin(v6 + 88, (__int64)v39, 16);
  v16 = *(_QWORD *)(v6 + 96);
  v17 = *(_QWORD *)(v6 + 88) ^ (*(_QWORD *)(v6 + 88) << 23);
  v18 = (v16 >> 26) ^ (v17 >> 17) ^ v16 ^ v17;
  *(_QWORD *)(v6 + 88) = v16;
  *(_QWORD *)(v6 + 96) = v18;
  v19 = (v18 + v16) % 0x7F;
  arc4random_buf((char *)&v30 - ((unsigned __int8)(v19 + 15) & 0xF0), v19);
  v20 = a3;
  v21 = v19 + a3;
  v22 = v21 + 8;
  memset(v38, 0, sizeof(v38));
  base64_encode_common(*(_QWORD *)(v6 + 40), *(unsigned int *)(v6 + 52), v38, 0, 1);
  v23 = strlen((const char *)v38);
  base64_encode_common(v39, 16, (char *)v38 + v23, 0, 1);
  aca_env_init(v6 + 128, (const char *)v38);
  aca_crypto_init(v6 + 128, v37, 1);
  aca_crypto_encrypt(v6 + 128, v37, (__int64)v33, v20, v7, &v34);
  if ( v37[0] )
    sub_100266054(v37[0]);
  for ( i = 0; i != 4; ++i )
    *((_BYTE *)v37 + i) = v39[i] ^ *(_BYTE *)(v6 + 48 + i);
  memmove(&v7[v20], (char *)&v30 - ((unsigned __int8)(v19 + 15) & 0xF0), v19);
  v25 = &v7[v22];
  *((_WORD *)v25 - 4) = v35;
  *(v25 - 6) = v36;
  *(_DWORD *)(v25 - 5) = v37[0];
  ss_md5_hmac_with_key((__int64)v39, (__int64)v7, v21 + 7, *(_QWORD *)(v6 + 40), *(_DWORD *)(v6 + 52));
  *(v25 - 1) = v39[0];
  if ( (int)v22 > *(_DWORD *)v32 )
  {
    v26 = v31;
    v27 = *v31;
    v28 = 2 * (int)v22;
    *v32 = v28;
    v33 = realloc(v27, v28);
    *v26 = v33;
  }
  memmove(v33, v7, v22);
  return v22;
}
