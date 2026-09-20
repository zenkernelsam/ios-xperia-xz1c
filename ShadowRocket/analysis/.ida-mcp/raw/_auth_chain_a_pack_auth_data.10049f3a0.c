// _auth_chain_a_pack_auth_data @ 0x10049f3a0
__int64 __fastcall auth_chain_a_pack_auth_data(char *__buf, __int64 a2, __int64 a3, __int64 a4, int a5, __int64 a6)
{
  const char *v10; // x25
  char *v11; // x27
  unsigned int v12; // w8
  char *v13; // x27
  unsigned __int16 v14; // w24
  unsigned __int16 v15; // w28
  int v16; // w0
  int v17; // w1
  uint8x8_t v18; // d0
  uint8x8_t v19; // d1
  unsigned __int8 *v20; // x0
  int v21; // w0
  const void *v22; // x27
  int v23; // w0
  size_t v24; // x28
  void *v25; // x26
  size_t v26; // x26
  void *v27; // x0
  int8x8_t v28; // d8
  char *v29; // x26
  __int64 v30; // x27
  unsigned __int64 v31; // x8
  int8x8_t v32; // d0
  size_t v33; // x0
  __int64 *v34; // x25
  _QWORD v36[2]; // [xsp+0h] [xbp-1D0h] BYREF
  __int64 v37; // [xsp+10h] [xbp-1C0h]
  int v38; // [xsp+1Ch] [xbp-1B4h]
  __int128 v39; // [xsp+20h] [xbp-1B0h] BYREF
  __int128 v40; // [xsp+30h] [xbp-1A0h] BYREF
  __int128 v41; // [xsp+40h] [xbp-190h] BYREF
  __int128 v42; // [xsp+50h] [xbp-180h]
  __int128 v43; // [xsp+60h] [xbp-170h]
  __int128 v44; // [xsp+70h] [xbp-160h]
  __int128 v45; // [xsp+80h] [xbp-150h]
  __int128 v46; // [xsp+90h] [xbp-140h]
  __int128 v47; // [xsp+A0h] [xbp-130h]
  __int128 v48; // [xsp+B0h] [xbp-120h]
  __int128 v49; // [xsp+C0h] [xbp-110h]
  __int128 v50; // [xsp+D0h] [xbp-100h]
  __int128 v51; // [xsp+E0h] [xbp-F0h]
  __int128 v52; // [xsp+F0h] [xbp-E0h]
  __int128 v53; // [xsp+100h] [xbp-D0h]
  __int128 v54; // [xsp+110h] [xbp-C0h]
  __int128 v55; // [xsp+120h] [xbp-B0h]
  __int128 v56; // [xsp+130h] [xbp-A0h]
  _BYTE v57[20]; // [xsp+14Ch] [xbp-84h] BYREF

  v38 = a5;
  v37 = a4;
  v10 = *(const char **)(a3 + 32);
  v11 = __buf + 4;
  v12 = *((_DWORD *)__buf + 1) + 1;
  *((_DWORD *)__buf + 1) = v12;
  if ( v12 >= 0xFF000001 )
  {
    arc4random_buf(__buf, 8u);
    arc4random_buf(v11, 4u);
    *((_DWORD *)__buf + 1) &= 0xFFFFFFu;
  }
  v36[1] = v36;
  v13 = (char *)v36 - ((*(unsigned __int16 *)(a2 + 58) + *(unsigned __int16 *)(a2 + 52) + 15) & 0x3FFF0);
  v14 = *(_WORD *)(a2 + 52);
  v15 = *(_WORD *)(a2 + 58);
  memcpy(v13, *(const void **)(a2 + 24), v14);
  memcpy(&v13[v14], *(const void **)(a2 + 40), v15);
  v16 = time(0);
  memintcopy_lt(v57, v16);
  v17 = *((_DWORD *)__buf + 1);
  *(_DWORD *)&v57[4] = *(_DWORD *)__buf;
  memintcopy_lt(&v57[8], v17);
  *(_DWORD *)&v57[12] = *(unsigned __int16 *)(a2 + 62);
  arc4random_buf((void *)a6, 4u);
  ss_md5_hmac_with_key(a3 + 56, a6, 4, (__int64)v13, (unsigned __int8)(v15 + v14));
  *(_QWORD *)(a6 + 4) = *(_QWORD *)(a3 + 56);
  if ( !*(_QWORD *)(a3 + 40) )
  {
    v20 = *(unsigned __int8 **)(a2 + 8);
    if ( !v20 || !*v20 )
      goto LABEL_8;
    *(_QWORD *)&v41 = 0;
    v21 = auth_server_param_parse(v20, &v41);
    if ( !(_QWORD)v41 )
    {
      if ( *(_QWORD *)(a3 + 40) )
        goto LABEL_9;
      goto LABEL_8;
    }
    memintcopy_lt((_DWORD *)(a3 + 48), v21);
    v22 = (const void *)v41;
    v23 = strlen((const char *)v41);
    *(_DWORD *)(a3 + 52) = v23;
    v24 = v23;
    v25 = malloc(v23);
    *(_QWORD *)(a3 + 40) = v25;
    memcpy(v25, v22, v24);
    if ( !v25 )
    {
LABEL_8:
      arc4random_buf((void *)(a3 + 48), 4u);
      v26 = *(unsigned __int16 *)(a2 + 58);
      *(_DWORD *)(a3 + 52) = v26;
      v27 = malloc(v26);
      *(_QWORD *)(a3 + 40) = v27;
      memcpy(v27, *(const void **)(a2 + 40), v26);
    }
  }
LABEL_9:
  v18.i32[0] = *(_DWORD *)(a3 + 48);
  v19.i32[0] = *(_DWORD *)(a3 + 64);
  v28 = veor_s8((int8x8_t)*(_OWORD *)&vmovl_u8(v19), (int8x8_t)*(_OWORD *)&vmovl_u8(v18));
  v55 = 0u;
  v56 = 0u;
  v53 = 0u;
  v54 = 0u;
  v51 = 0u;
  v52 = 0u;
  v49 = 0u;
  v50 = 0u;
  v47 = 0u;
  v48 = 0u;
  v45 = 0u;
  v46 = 0u;
  v43 = 0u;
  v44 = 0u;
  v41 = 0u;
  v42 = 0u;
  v29 = (char *)v36 - ((*(unsigned int *)(a3 + 52) + 15LL) & 0x1FFFFFFF0LL);
  v30 = *(unsigned int *)(a3 + 52);
  memcpy(v29, *(const void **)(a3 + 40), (int)v30);
  base64_encode_common(v29, v30, &v41, 0, 1);
  LODWORD(v29) = strlen(v10);
  v31 = 1431655766LL * (*(_DWORD *)(a3 + 52) + 2);
  LODWORD(v30) = HIDWORD(v31) + (v31 >> 63);
  memcpy((char *)&v41 + 4 * (int)v30, v10, (int)v29);
  bytes_to_key_with_size((__int64)&v41, (int)v29 + 4 * (int)v30, &v40, 0x10u);
  ss_aes_128_cbc((__int64)v57, (__int64)&v39, (__int64)&v40);
  *(_DWORD *)v57 = vuzp1_s8(v28, v32).u32[0];
  *(_OWORD *)&v57[4] = v39;
  ss_md5_hmac_with_key(a3 + 72, (__int64)v57, 20, *(_QWORD *)(a3 + 40), *(_DWORD *)(a3 + 52));
  *(_OWORD *)(a6 + 12) = *(_OWORD *)v57;
  *(_DWORD *)(a6 + 28) = *(_DWORD *)&v57[16];
  *(_DWORD *)(a6 + 32) = *(_DWORD *)(a3 + 72);
  v55 = 0u;
  v56 = 0u;
  v53 = 0u;
  v54 = 0u;
  v51 = 0u;
  v52 = 0u;
  v49 = 0u;
  v50 = 0u;
  v47 = 0u;
  v48 = 0u;
  v45 = 0u;
  v46 = 0u;
  v43 = 0u;
  v44 = 0u;
  v41 = 0u;
  v42 = 0u;
  base64_encode_common(*(_QWORD *)(a3 + 40), *(unsigned int *)(a3 + 52), &v41, 0, 1);
  v33 = strlen((const char *)&v41);
  base64_encode_common(a3 + 56, 16, (char *)&v41 + v33, 0, 1);
  *(_DWORD *)(a3 + 120) = 1;
  aca_env_init(a3 + 128, (const char *)&v41);
  v34 = (__int64 *)malloc(0x20u);
  *(_QWORD *)(a3 + 208) = v34;
  *(_QWORD *)(a3 + 216) = malloc(0x20u);
  aca_crypto_init(a3 + 128, v34, 1);
  aca_crypto_init(a3 + 128, *(__int64 **)(a3 + 216), 0);
  return (unsigned int)auth_chain_a_pack_data(v37, v38, (char *)(a6 + 36), a3, a2) + 36;
}
