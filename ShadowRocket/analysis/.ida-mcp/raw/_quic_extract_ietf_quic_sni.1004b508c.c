// _quic_extract_ietf_quic_sni @ 0x1004b508c
__int64 __fastcall quic_extract_ietf_quic_sni(char *a1, size_t a2, void *a3, size_t a4)
{
  unsigned int v8; // w8
  void *v9; // x21
  __int64 v10; // x24
  size_t v11; // x25
  __int64 v12; // x26
  unsigned __int64 v13; // x8
  unsigned int v14; // w10
  unsigned __int64 v15; // x27
  unsigned __int64 v16; // x28
  __int64 v17; // x9
  __int64 v18; // x9
  char *v19; // x10
  unsigned int v20; // t1
  unsigned __int64 v21; // x25
  _BYTE *v22; // x21
  __int64 sni_from_tls; // x19
  void *v25; // x0
  __int64 v26; // x0
  unsigned __int64 v27; // x22
  unsigned int v28; // w0
  unsigned __int64 v29; // x4
  __int64 v30; // x21
  unsigned __int8 *v31; // x8
  __int64 v32; // x9
  unsigned int v33; // t1
  size_t v34; // x1
  _BYTE *v35; // x23
  unsigned int v36; // w0
  size_t v37; // x8
  size_t v38; // x22
  unsigned __int64 v39; // x9
  unsigned __int64 v40; // x28
  size_t v41; // x26
  int v42; // w9
  unsigned __int8 *v43; // x8
  unsigned int v45; // w10
  unsigned __int64 v46; // x9
  unsigned __int64 v47; // x25
  __int64 v48; // x10
  __int64 v49; // x10
  unsigned __int8 *v50; // x11
  unsigned int v51; // t1
  size_t v52; // x10
  unsigned int v53; // w12
  unsigned __int64 v54; // x11
  size_t v55; // x24
  __int64 v56; // x12
  __int64 v57; // x12
  unsigned __int8 *v58; // x8
  unsigned int v59; // t1
  unsigned __int64 v60; // x8
  unsigned __int64 v61; // x13
  size_t v62; // x10
  unsigned __int64 v64; // x14
  size_t v65; // x11
  unsigned int v67; // w15
  unsigned __int64 v68; // x12
  unsigned __int64 v69; // x10
  __int64 v70; // x15
  __int64 v71; // x15
  unsigned __int8 *v72; // x8
  unsigned int v73; // t1
  size_t v74; // x8
  unsigned __int64 v75; // x11
  unsigned __int64 v76; // x12
  unsigned __int64 v77; // x11
  size_t v78; // x8
  unsigned __int64 v80; // x11
  unsigned __int64 v81; // x9
  size_t v82; // x8
  unsigned __int64 v84; // x9
  bool v85; // cf
  size_t v86; // x8
  unsigned __int64 v88; // x9
  unsigned __int64 v90; // x8
  size_t v91; // x8
  unsigned __int64 v92; // x10
  unsigned int v93; // w11
  unsigned __int64 v94; // x9
  unsigned __int64 v95; // x10
  __int64 v96; // x11
  __int64 v97; // x11
  unsigned __int8 *v98; // x12
  unsigned int v99; // t1
  size_t v100; // x8
  int v101; // w9
  unsigned __int64 v102; // x1
  unsigned __int64 v103; // [xsp+10h] [xbp-1310h]
  _BYTE *v104; // [xsp+18h] [xbp-1308h]
  __int64 v105; // [xsp+20h] [xbp-1300h]
  __int64 v106; // [xsp+28h] [xbp-12F8h]
  unsigned __int64 v107; // [xsp+28h] [xbp-12F8h]
  _BYTE v108[16]; // [xsp+34h] [xbp-12ECh] BYREF
  char v109[12]; // [xsp+44h] [xbp-12DCh] BYREF
  char v110[16]; // [xsp+50h] [xbp-12D0h] BYREF
  _BYTE v111[256]; // [xsp+60h] [xbp-12C0h] BYREF
  _BYTE v112[2048]; // [xsp+160h] [xbp-11C0h] BYREF
  _BYTE v113[1200]; // [xsp+960h] [xbp-9C0h] BYREF
  _BYTE v114[1200]; // [xsp+E10h] [xbp-510h] BYREF

  bzero(v114, 0x4B0u);
  bzero(v113, 0x4B0u);
  if ( a2 < 0x14 || (*a1 & 0xB0) != 0x80 )
    return 0xFFFFFFFFLL;
  v8 = bswap32(*(_DWORD *)(a1 + 1));
  switch ( v8 )
  {
    case 0xFF00001D:
      v9 = &unk_100671D4C;
      break;
    case 1u:
      v9 = &unk_100671D24;
      break;
    case 0x6B3343CFu:
      v9 = &unk_100671D38;
      break;
    default:
      return 0xFFFFFFFFLL;
  }
  v10 = (unsigned __int8)a1[5];
  v11 = v10 + 6;
  if ( v10 + 6 > a2 )
    return 0xFFFFFFFFLL;
  __memcpy_chk(v111, a1 + 6, (unsigned __int8)a1[5], 256);
  if ( v11 >= a2 )
    return 0xFFFFFFFFLL;
  v12 = (unsigned __int8)a1[v11];
  v13 = v10 + v12 + 7;
  if ( a2 <= v13 )
    return 0xFFFFFFFFLL;
  v14 = (unsigned __int8)a1[v13];
  v15 = 1LL << ((unsigned __int8)a1[v13] >> 6);
  if ( a2 - v13 < v15 )
    return 0xFFFFFFFFLL;
  v16 = v14 & 0x3F;
  if ( v14 >= 0x40 )
  {
    if ( (unsigned int)v15 <= 2 )
      v17 = 2;
    else
      v17 = (unsigned int)v15;
    v18 = v17 - 1;
    v19 = &a1[v12 + 8 + v10];
    do
    {
      v20 = (unsigned __int8)*v19++;
      v16 = v20 | (v16 << 8);
      --v18;
    }
    while ( v18 );
  }
  v21 = v13 + v15 + v16;
  if ( a2 == v21 )
    return 0xFFFFFFFFLL;
  if ( a2 - v21 < 1LL << ((unsigned __int8)a1[v21] >> 6) )
    return 0xFFFFFFFFLL;
  v106 = 1LL << ((unsigned __int8)a1[v21] >> 6);
  if ( (sub_1004B57B8(v111, v10, v9, v110, v109, v108) & 0x80000000) != 0 )
    return 0xFFFFFFFFLL;
  if ( a2 < 0x801 )
  {
    v22 = v112;
  }
  else
  {
    v22 = malloc(a2);
    if ( !v22 )
      return 0xFFFFFFFFLL;
  }
  v25 = memcpy(v22, a1, a2);
  v26 = sub_100265F9C(v25);
  if ( !v26 )
  {
    sni_from_tls = 0xFFFFFFFFLL;
    goto LABEL_139;
  }
  v27 = v21 + v106;
  v105 = v26;
  v28 = sub_1004B5968(v22, a2, v21 + v106, v108);
  if ( (v28 & 0x80000000) != 0 )
  {
    sni_from_tls = 0xFFFFFFFFLL;
    goto LABEL_138;
  }
  v104 = v22;
  if ( v28 )
  {
    v29 = 0;
    v30 = v28;
    v31 = &v104[v16 + 7 + v12 + v10 + v15 + v106];
    v32 = v28;
    do
    {
      v33 = *v31++;
      v29 = v33 | (v29 << 8);
      --v32;
    }
    while ( v32 );
  }
  else
  {
    v30 = 0;
  }
  v34 = a2 - (v27 + v30);
  v35 = &v104[v27 + v30];
  v36 = sub_1004B5AB0(v35, v34, v104);
  if ( (v36 & 0x80000000) != 0 )
  {
    sni_from_tls = 0xFFFFFFFFLL;
    v22 = v104;
    goto LABEL_138;
  }
  v37 = 0;
  v103 = 0;
  v38 = v36;
  v39 = (unsigned __int64)&v104[v15 + v16 + v30 + v12 + v10 + v106];
  v40 = v39 + 8;
  v107 = v39 + 9;
  while ( v37 < v38 )
  {
    v41 = v37 + 1;
    v42 = (unsigned __int8)v35[v37];
    if ( v42 == 6 )
    {
      if ( v38 == v41 )
        break;
      v45 = (unsigned __int8)v35[v41];
      v46 = 1LL << (v35[v41] >> 6);
      if ( v38 - v41 < v46 )
        break;
      v47 = v45 & 0x3F;
      if ( v45 >= 0x40 )
      {
        if ( (unsigned int)v46 <= 2 )
          v48 = 2;
        else
          v48 = (unsigned int)v46;
        v49 = v48 - 1;
        v50 = (unsigned __int8 *)(v107 + v37);
        do
        {
          v51 = *v50++;
          v47 = v51 | (v47 << 8);
          --v49;
        }
        while ( v49 );
      }
      v52 = v41 + v46;
      if ( v38 == v41 + v46 )
        break;
      v53 = (unsigned __int8)v35[v52];
      v54 = 1LL << (v35[v52] >> 6);
      if ( v38 - (v41 + v46) < v54 )
        break;
      v55 = v53 & 0x3F;
      if ( v53 >= 0x40 )
      {
        if ( (unsigned int)v54 <= 2 )
          v56 = 2;
        else
          v56 = (unsigned int)v54;
        v57 = v56 - 1;
        v58 = (unsigned __int8 *)(v107 + v37 + v46);
        do
        {
          v59 = *v58++;
          v55 = v59 | (v55 << 8);
          --v57;
        }
        while ( v57 );
      }
      v41 = v55 + v52 + v54;
      if ( v41 > v38 )
        break;
      if ( v55 + v47 <= 0x4B0 )
      {
        memcpy(&v114[v47], &v35[v52 + v54], v55);
        memset(&v113[v47], 1, v55);
        v60 = v103;
        if ( v55 + v47 > v103 )
          v60 = v55 + v47;
        v103 = v60;
      }
      goto LABEL_126;
    }
    if ( v42 == 1 )
      goto LABEL_126;
    if ( !v35[v37] )
    {
      if ( v38 > v41 )
      {
        v43 = (unsigned __int8 *)(v40 + v37);
        while ( !*v43++ )
        {
          if ( v38 == ++v41 )
          {
            v41 = v38;
            break;
          }
        }
      }
LABEL_126:
      v101 = 0;
      goto LABEL_127;
    }
    if ( (v42 & 0xFE) == 2 )
    {
      if ( v38 == v41 )
        break;
      v61 = 1LL << (v35[v41] >> 6);
      v62 = v41 + v61;
      if ( v38 - v41 < v61 || v38 == v62 )
        break;
      v64 = 1LL << (v35[v62] >> 6);
      v65 = v62 + v64;
      if ( v38 - v62 < v64 || v38 == v65 )
        break;
      v67 = (unsigned __int8)v35[v65];
      v68 = 1LL << (v35[v65] >> 6);
      if ( v38 - v65 < v68 )
        break;
      v69 = v67 & 0x3F;
      if ( v67 >= 0x40 )
      {
        if ( (unsigned int)v68 <= 2 )
          v70 = 2;
        else
          v70 = (unsigned int)v68;
        v71 = v70 - 1;
        v72 = (unsigned __int8 *)(v107 + v61 + v37 + v64);
        do
        {
          v73 = *v72++;
          v69 = v73 | (v69 << 8);
          --v71;
        }
        while ( v71 );
      }
      v74 = v65 + v68;
      v75 = v38 - (v65 + v68);
      if ( !v75 )
        break;
      v76 = 1LL << (v35[v74] >> 6);
      if ( v75 < v76 )
        break;
      v41 = v74 + v76;
      if ( v69 )
      {
        while ( v38 != v41 )
        {
          v77 = 1LL << (v35[v41] >> 6);
          v78 = v41 + v77;
          if ( v38 - v41 < v77 || v38 == v78 )
            break;
          v80 = 1LL << (v35[v78] >> 6);
          if ( v38 - v78 < v80 )
            break;
          v41 = v78 + v80;
          if ( !--v69 )
            goto LABEL_95;
        }
        break;
      }
LABEL_95:
      if ( v42 == 3 )
      {
        if ( v38 == v41 )
          break;
        v81 = 1LL << (v35[v41] >> 6);
        v82 = v41 + v81;
        if ( v38 - v41 < v81 || v38 == v82 )
          break;
        v84 = 1LL << (v35[v82] >> 6);
        v85 = v38 - v82 >= v84;
        v86 = v82 + v84;
        if ( !v85 || v38 == v86 )
          break;
        v88 = 1LL << (v35[v86] >> 6);
        if ( v38 - v86 < v88 )
          break;
        v41 = v86 + v88;
      }
      goto LABEL_126;
    }
    if ( (v42 & 0xFE) != 0x1C || v38 == v41 )
      break;
    v90 = 1LL << (v35[v41] >> 6);
    if ( v38 - v41 < v90 )
      break;
    v91 = v41 + v90;
    if ( v42 == 28 )
    {
      if ( v38 == v91 )
        break;
      v92 = 1LL << (v35[v91] >> 6);
      if ( v38 - v91 < v92 )
        break;
      v91 += v92;
    }
    if ( v38 == v91 )
      break;
    v93 = (unsigned __int8)v35[v91];
    v94 = 1LL << (v35[v91] >> 6);
    if ( v38 - v91 < v94 )
      break;
    v95 = v93 & 0x3F;
    if ( v93 >= 0x40 )
    {
      if ( (unsigned int)v94 <= 2 )
        v96 = 2;
      else
        v96 = (unsigned int)v94;
      v97 = v96 - 1;
      v98 = (unsigned __int8 *)(v40 + v91);
      do
      {
        v99 = *v98++;
        v95 = v99 | (v95 << 8);
        --v97;
      }
      while ( v97 );
    }
    v100 = v91 + v94;
    v41 = v95 + v100;
    if ( v95 + v100 <= v38 )
      goto LABEL_126;
    v101 = 9;
    v41 = v100;
LABEL_127:
    v37 = v41;
    if ( v101 )
      break;
  }
  if ( v103 )
  {
    v102 = 0;
    while ( v113[v102] )
    {
      if ( v103 == ++v102 )
      {
        v102 = v103;
        goto LABEL_135;
      }
    }
    if ( !v102 )
      goto LABEL_136;
LABEL_135:
    sni_from_tls = quic_extract_sni_from_tls(v114, v102, a3, a4);
  }
  else
  {
LABEL_136:
    sni_from_tls = 0xFFFFFFFFLL;
  }
  v22 = v104;
LABEL_138:
  sub_100266054(v105);
LABEL_139:
  if ( v22 != v112 )
    free(v22);
  return sni_from_tls;
}
