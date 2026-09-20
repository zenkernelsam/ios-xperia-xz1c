// _tls12_ticket_auth_client_encode @ 0x1004a1784
__int64 __fastcall tls12_ticket_auth_client_encode(__int64 a1, void **a2, int a3, size_t *a4)
{
  _OWORD *v4; // x22
  unsigned int v6; // w24
  void **v7; // x27
  _BYTE *v9; // x20
  __int64 v10; // x28
  int v11; // w8
  __int64 v12; // x22
  size_t v13; // x1
  _OWORD *v14; // x25
  int v15; // w21
  int v16; // w22
  int v17; // w19
  char *v18; // x0
  char *v19; // x23
  __int64 v20; // x21
  size_t v21; // x25
  unsigned int v22; // w8
  char *v23; // x8
  char *v24; // x25
  __int64 v25; // x21
  int v26; // w27
  size_t v27; // x26
  unsigned int v28; // w8
  char *v29; // x8
  char *v30; // x8
  void *v31; // x0
  size_t v32; // x1
  void *v33; // x0
  char *v34; // x8
  void *v35; // x0
  size_t v36; // x1
  int v37; // w21
  int v38; // w19
  char *v39; // x0
  char *v40; // x8
  const char *v41; // x24
  int v42; // w9
  __int64 v43; // x8
  int v44; // w19
  size_t v45; // x25
  char *v46; // x24
  size_t v47; // x26
  void **v48; // x21
  char *v49; // x27
  char *v50; // x19
  __int128 v51; // q0
  void *v52; // x0
  void *v53; // x22
  size_t v54; // x0
  size_t v55; // x25
  int v56; // w8
  const char *v57; // x10
  const char *v58; // x9
  unsigned __int64 v59; // x0
  size_t v60; // x24
  int v61; // w21
  _OWORD *v62; // x9
  size_t v63; // x25
  char *v64; // x26
  __int128 v65; // q0
  void *v66; // x0
  size_t v67; // x1
  int __src; // [xsp+20h] [xbp-860h] BYREF
  char v72; // [xsp+24h] [xbp-85Ch]
  __int16 v73; // [xsp+25h] [xbp-85Bh]
  char v74; // [xsp+27h] [xbp-859h]
  char v75; // [xsp+28h] [xbp-858h]
  char v76; // [xsp+29h] [xbp-857h]
  char v77; // [xsp+2Ah] [xbp-856h]
  char v78; // [xsp+2Bh] [xbp-855h]
  char v79; // [xsp+2Ch] [xbp-854h]
  char v80; // [xsp+2Dh] [xbp-853h]
  __int16 v81; // [xsp+2Eh] [xbp-852h] BYREF

  v4 = *(_OWORD **)(a1 + 16);
  if ( !v4 )
    return 0xFFFFFFFFLL;
  v6 = a3;
  v7 = a2;
  v9 = *a2;
  v10 = *(_QWORD *)(a1 + 72);
  v11 = *(_DWORD *)(v10 + 24);
  if ( v11 == 8 )
  {
    if ( a3 <= 1023 )
    {
      v12 = (unsigned int)(a3 + 5);
      if ( (int)v12 > *(_DWORD *)a4 )
      {
        v13 = 2 * (int)v12;
        *a4 = v13;
        v9 = realloc(v9, v13);
        *v7 = v9;
      }
      memmove(v9 + 5, v9, (int)v6);
      *(_WORD *)v9 = 791;
      v9[2] = 3;
      v9[3] = BYTE1(v6);
      v9[4] = v6;
      return v12;
    }
    v19 = (char *)malloc((unsigned int)(a3 + 4096));
    if ( v6 < 0x801 )
    {
      v20 = 0;
      LODWORD(v12) = 0;
    }
    else
    {
      LODWORD(v20) = 0;
      LODWORD(v12) = 0;
      LODWORD(v21) = v6;
      do
      {
        v22 = (xorshift128plus() & 0xFFF) + 100;
        if ( v22 >= (unsigned int)v21 )
          v21 = (unsigned int)v21;
        else
          v21 = v22;
        v23 = &v19[(unsigned int)v12];
        *(_WORD *)v23 = 791;
        v23[2] = 3;
        v23[3] = BYTE1(v21);
        v23[4] = v21;
        memcpy(v23 + 5, &v9[(unsigned int)v20], v21);
        v12 = (unsigned int)(v12 + v21 + 5);
        v20 = (unsigned int)(v21 + v20);
        LODWORD(v21) = v6 - v20;
      }
      while ( (int)(v6 - v20) > 2048 );
      if ( (int)v21 < 1 )
        goto LABEL_30;
      v6 -= v20;
    }
    v30 = &v19[(unsigned int)v12];
    *(_WORD *)v30 = 791;
    v30[2] = 3;
    v30[3] = BYTE1(v6);
    v30[4] = v6;
    memcpy(v30 + 5, &v9[v20], v6);
    v12 = (unsigned int)v12 + v6 + 5;
LABEL_30:
    if ( (int)v12 > *(_DWORD *)a4 )
    {
      v31 = *v7;
      v32 = 2 * (int)v12;
      *a4 = v32;
      v9 = realloc(v31, v32);
      *v7 = v9;
    }
    memcpy(v9, v19, (int)v12);
    v33 = v19;
    goto LABEL_80;
  }
  if ( a3 < 1 )
    goto LABEL_44;
  if ( (unsigned int)a3 > 0x3FF )
  {
    v24 = (char *)malloc((unsigned int)(a3 + 4096));
    if ( v6 < 0x801 )
    {
      v25 = 0;
      v26 = 0;
      LODWORD(v27) = v6;
    }
    else
    {
      LODWORD(v25) = 0;
      v26 = 0;
      LODWORD(v27) = v6;
      do
      {
        v28 = (xorshift128plus() & 0xFFF) + 100;
        if ( v28 >= (unsigned int)v27 )
          v27 = (unsigned int)v27;
        else
          v27 = v28;
        v29 = &v24[v26];
        *(_WORD *)v29 = 791;
        v29[2] = 3;
        v29[3] = BYTE1(v27);
        v29[4] = v27;
        memcpy(v29 + 5, &v9[(unsigned int)v25], v27);
        v26 += v27 + 5;
        v25 = (unsigned int)(v27 + v25);
        LODWORD(v27) = v6 - v25;
      }
      while ( (int)(v6 - v25) > 2048 );
      if ( (int)v27 < 1 )
        goto LABEL_35;
    }
    v34 = &v24[v26];
    *(_WORD *)v34 = 791;
    v34[2] = 3;
    v34[3] = BYTE1(v27);
    v34[4] = v27;
    memcpy(v34 + 5, &v9[v25], (unsigned int)v27);
    v26 += v27 + 5;
LABEL_35:
    if ( v26 > *(_DWORD *)a4 )
    {
      v35 = *a2;
      v36 = 2 * v26;
      *a4 = v36;
      v9 = realloc(v35, v36);
      *a2 = v9;
    }
    v37 = *(_DWORD *)(v10 + 16);
    v38 = v37 + v26;
    if ( *(_QWORD *)v10 )
    {
      v39 = (char *)realloc(*(void **)v10, v37 + v26);
      v37 = *(_DWORD *)(v10 + 16);
      v38 = v37 + v26;
    }
    else
    {
      v39 = (char *)malloc(v38);
    }
    *(_QWORD *)v10 = v39;
    memcpy(&v39[v37], v24, v26);
    *(_DWORD *)(v10 + 16) = v38;
    free(v24);
    v7 = a2;
    goto LABEL_43;
  }
  v14 = *(_OWORD **)(a1 + 16);
  v15 = *(_DWORD *)(v10 + 16);
  v16 = a3 + 5;
  v17 = a3 + 5 + v15;
  if ( *(_QWORD *)v10 )
  {
    v18 = (char *)realloc(*(void **)v10, v17);
    v15 = *(_DWORD *)(v10 + 16);
    v17 = v16 + v15;
  }
  else
  {
    v18 = (char *)malloc(v17);
  }
  *(_QWORD *)v10 = v18;
  v40 = &v18[v15];
  *(_WORD *)v40 = 791;
  v40[2] = 3;
  v40[3] = BYTE1(v6);
  v40[4] = v6;
  memcpy(v40 + 5, v9, v6);
  *(_DWORD *)(v10 + 16) = v17;
  v4 = v14;
LABEL_43:
  v11 = *(_DWORD *)(v10 + 24);
LABEL_44:
  if ( v11 )
  {
    if ( !v6 )
    {
      v45 = *(int *)(v10 + 16) + 43LL;
      v46 = (char *)malloc(v45);
      *(_DWORD *)(v46 + 7) = 536871683;
      *(_QWORD *)v46 = 0x316010100030314LL;
      arc4random_buf(v46 + 11, 0x16u);
      v47 = *(unsigned __int16 *)(a1 + 58);
      v48 = v7;
      v49 = (char *)malloc(v47 + 52);
      v50 = &v49[v47];
      memcpy(v49, *(const void **)(a1 + 40), v47);
      v51 = v4[1];
      *(_OWORD *)v50 = *v4;
      *((_OWORD *)v50 + 1) = v51;
      ss_sha1_hmac_with_key((__int64)&v49[v47 + 32], (__int64)v46, 33, (__int64)v49, v47 + 32);
      *(_QWORD *)(v46 + 33) = *(_QWORD *)&v49[v47 + 32];
      *(_WORD *)(v46 + 41) = *(_WORD *)&v49[v47 + 40];
      v52 = v49;
      v7 = v48;
      free(v52);
      v53 = *(void **)v10;
      memcpy(v46 + 43, *(const void **)v10, *(int *)(v10 + 16));
      free(v53);
      *(_QWORD *)v10 = 0;
      *(_DWORD *)(v10 + 24) = 8;
      v12 = v45;
      goto LABEL_77;
    }
    return 0;
  }
  v72 = 0;
  __src = 16777727;
  v41 = *(const char **)(a1 + 8);
  if ( !v41 || (v42 = *(unsigned __int8 *)v41, !*v41) )
  {
    v41 = *(const char **)a1;
    goto LABEL_58;
  }
  v43 = 1;
  v44 = 1;
  while ( v42 == 44 )
  {
    ++v44;
LABEL_54:
    v42 = (unsigned __int8)v41[v43++];
  }
  if ( v42 )
    goto LABEL_54;
  if ( v44 == 1 )
  {
LABEL_58:
    v54 = strlen(v41);
    if ( !v54 )
      goto LABEL_73;
    goto LABEL_59;
  }
  v56 = xorshift128plus() % (unsigned __int64)v44;
  v57 = v41 + 1;
  v58 = v41;
  while ( 2 )
  {
    if ( *(v57 - 1) == 44 )
    {
      if ( !v56 )
        goto LABEL_72;
      --v56;
      v41 = v57;
      goto LABEL_68;
    }
    if ( *(v57 - 1) )
    {
LABEL_68:
      ++v58;
      ++v57;
      continue;
    }
    break;
  }
  if ( v56 )
  {
    v41 = 0;
    goto LABEL_73;
  }
LABEL_72:
  v54 = v58 - v41;
  if ( v58 == v41 )
  {
LABEL_73:
    v55 = 0;
    goto LABEL_74;
  }
LABEL_59:
  if ( (unsigned int)(unsigned __int8)v41[v54 - 1] - 48 >= 0xA )
    v55 = v54;
  else
    v55 = 0;
LABEL_74:
  v73 = 0;
  v74 = (unsigned __int16)(v55 + 5) >> 8;
  v75 = v55 + 5;
  v76 = (unsigned __int16)(v55 + 3) >> 8;
  v77 = v55 + 3;
  v78 = 0;
  v79 = BYTE1(v55);
  v80 = v55;
  if ( v55 )
    __memcpy_chk(&v81, v41, v55, 2034);
  *(_QWORD *)((char *)&__src + ((__int64)((v55 << 32) + 0xE00000000LL) >> 32)) = 0xD000230000001700LL;
  v59 = xorshift128plus();
  v60 = 2 * (unsigned int)(v59 % 0xA4) + 64;
  *((_BYTE *)&__src + ((__int64)((v55 << 32) + 0x1500000000LL) >> 32)) = 2 * (v59 % 0xA4) + 64;
  *((_BYTE *)&__src + ((__int64)((v55 << 32) + 0x1400000000LL) >> 32)) = BYTE1(v60);
  arc4random_buf((char *)&__src + (int)v55 + 22, v60);
  v61 = v60 + v55 + 22;
  v62 = (_OWORD *)((char *)&__src + v61);
  *v62 = xmmword_10066FE34;
  v62[1] = xmmword_10066FE44;
  v62[2] = xmmword_10066FE54;
  *(_OWORD *)((char *)v62 + 43) = *(__int128 *)((char *)&xmmword_10066FE54 + 11);
  v63 = v61 + 169LL;
  v46 = (char *)malloc(v63);
  v64 = &v46[v63 - 59 - v61];
  memcpy(v64, &__src, v61 + 59);
  *((_WORD *)v64 - 1) = bswap32(v61 + 59) >> 16;
  *(_OWORD *)(v64 - 34) = xmmword_10066FE13;
  *(_OWORD *)(v64 - 18) = xmmword_10066FE23;
  v65 = *v4;
  *(_OWORD *)(v64 - 50) = v4[1];
  *(_OWORD *)(v64 - 66) = v65;
  *(v64 - 67) = 32;
  tls12_ticket_pack_auth_data(v4, a1, (__int64)(v64 - 99));
  *(_WORD *)(v64 - 101) = 771;
  *(v64 - 102) = v61 - 96;
  *(v64 - 103) = (unsigned __int16)(v61 + 160) >> 8;
  *(_WORD *)(v64 - 105) = 1;
  *(v64 - 106) = v61 - 92;
  *(v64 - 107) = (unsigned __int16)(v61 + 164) >> 8;
  *(v64 - 108) = 1;
  *((_WORD *)v64 - 55) = 790;
  v12 = v63;
  *(_DWORD *)(v10 + 24) = 1;
LABEL_77:
  if ( (int)v12 > *(_DWORD *)a4 )
  {
    v66 = *v7;
    v67 = 2 * (int)v12;
    *a4 = v67;
    v9 = realloc(v66, v67);
    *v7 = v9;
  }
  memmove(v9, v46, (int)v12);
  v33 = v46;
LABEL_80:
  free(v33);
  return v12;
}
