// _pcre_compile2 @ 0x1004a2704
unsigned int *__fastcall pcre_compile2(char *__s, unsigned int a2, int *a3, const char **a4, _DWORD *a5, char *a6)
{
  _DWORD *v7; // x23
  char *v11; // x28
  int v12; // w27
  unsigned int *v13; // x24
  int v14; // w27
  char *v15; // x22
  unsigned int v16; // w21
  int v17; // w8
  int v18; // w8
  __int64 v19; // x8
  int v20; // w10
  unsigned int v21; // w9
  __int64 v22; // x8
  int v23; // w10
  unsigned int v24; // w9
  char *v25; // x11
  int v26; // t1
  bool v27; // cc
  int v28; // w9
  char *v29; // x11
  int v30; // t1
  unsigned int v32; // w9
  __int64 v33; // x22
  const char *v34; // x8
  int v35; // w10
  unsigned int v38; // w10
  char v39; // w9
  int v40; // w8
  char *v41; // x22
  int v42; // w22
  _DWORD *v43; // x0
  int v44; // w11
  int v45; // w9
  char *v46; // x8
  int v47; // w8
  int v48; // w22
  int *v49; // x9
  int v50; // w23
  const void *v51; // x26
  unsigned int v52; // w10
  size_t v53; // x28
  _WORD *v54; // x27
  __int64 v55; // x21
  int v56; // w23
  int v57; // w0
  bool v58; // vf
  __int16 v59; // w9
  int v60; // w10
  __int64 v61; // x26
  unsigned __int8 *v62; // x28
  unsigned __int8 *v63; // x28
  _BYTE *v64; // x9
  unsigned __int8 *bracket; // x0
  int v66; // w8
  unsigned int v67; // w9
  unsigned __int8 *v68; // x21
  int v69; // w27
  unsigned __int8 *v70; // x0
  unsigned __int8 *v71; // x23
  unsigned __int8 *v72; // x21
  unsigned __int8 v73; // w22
  signed int v74; // w0
  unsigned int v75; // w19
  unsigned __int8 *v76; // x20
  char v77; // w8
  unsigned __int8 v78; // w0
  int v79; // w8
  int v80; // w8
  char v81; // w8
  char v82; // w9
  __int64 v83; // x10
  int v84; // w8
  _DWORD *v85; // [xsp+40h] [xbp-12D0h]
  char *v86; // [xsp+48h] [xbp-12C8h]
  unsigned __int8 *v87; // [xsp+50h] [xbp-12C0h]
  _WORD *v88; // [xsp+58h] [xbp-12B8h]
  unsigned int v89; // [xsp+64h] [xbp-12ACh]
  char *v90; // [xsp+68h] [xbp-12A8h]
  int v91; // [xsp+68h] [xbp-12A8h]
  int v92; // [xsp+74h] [xbp-129Ch]
  unsigned int v93; // [xsp+74h] [xbp-129Ch]
  unsigned int v94; // [xsp+78h] [xbp-1298h]
  int *v95; // [xsp+78h] [xbp-1298h]
  unsigned int v96; // [xsp+80h] [xbp-1290h]
  int v97; // [xsp+80h] [xbp-1290h]
  char *v98; // [xsp+88h] [xbp-1288h] BYREF
  char *v99; // [xsp+90h] [xbp-1280h]
  char *v100; // [xsp+98h] [xbp-1278h]
  char *v101; // [xsp+A0h] [xbp-1270h]
  void *v102; // [xsp+A8h] [xbp-1268h]
  unsigned __int8 *v103; // [xsp+B0h] [xbp-1260h]
  char *v104; // [xsp+B8h] [xbp-1258h]
  char *v105; // [xsp+C0h] [xbp-1250h]
  _BYTE *v106; // [xsp+C8h] [xbp-1248h]
  __int64 v107; // [xsp+D0h] [xbp-1240h]
  void *v108; // [xsp+D8h] [xbp-1238h]
  _WORD *v109; // [xsp+E0h] [xbp-1230h]
  __int64 v110; // [xsp+E8h] [xbp-1228h]
  __int128 v111; // [xsp+F0h] [xbp-1220h]
  __int64 v112; // [xsp+100h] [xbp-1210h]
  __int64 v113; // [xsp+108h] [xbp-1208h]
  __int64 v114; // [xsp+110h] [xbp-1200h]
  __int64 v115; // [xsp+118h] [xbp-11F8h]
  __int64 v116; // [xsp+120h] [xbp-11F0h]
  __int64 v117; // [xsp+128h] [xbp-11E8h]
  __int64 v118; // [xsp+130h] [xbp-11E0h]
  int v119; // [xsp+138h] [xbp-11D8h]
  __int64 v120; // [xsp+13Ch] [xbp-11D4h]
  __int16 v121; // [xsp+144h] [xbp-11CCh]
  char *v122; // [xsp+148h] [xbp-11C8h] BYREF
  unsigned __int8 *v123; // [xsp+150h] [xbp-11C0h] BYREF
  int valid; // [xsp+158h] [xbp-11B8h] BYREF
  int v125; // [xsp+15Ch] [xbp-11B4h] BYREF
  int v126; // [xsp+160h] [xbp-11B0h] BYREF
  int v127; // [xsp+164h] [xbp-11ACh] BYREF
  int v128; // [xsp+168h] [xbp-11A8h] BYREF
  int v129; // [xsp+16Ch] [xbp-11A4h] BYREF
  char v130; // [xsp+170h] [xbp-11A0h] BYREF
  _BYTE v131[4096]; // [xsp+2B0h] [xbp-1060h] BYREF

  v129 = 1;
  valid = 0;
  v122 = __s;
  if ( !a4 )
  {
    if ( !a3 )
      return 0;
    v13 = 0;
    *a3 = 99;
    return v13;
  }
  v7 = a5;
  *a4 = 0;
  if ( a3 )
    *a3 = 0;
  if ( !a5 )
  {
    v12 = 16;
    goto LABEL_84;
  }
  *a5 = 0;
  if ( a6 )
    v11 = a6;
  else
    v11 = (char *)&_pcre_default_tables;
  v98 = v11;
  v99 = v11 + 256;
  v100 = v11 + 512;
  v101 = v11 + 832;
  if ( (a2 & 0xD8008580) != 0 )
  {
    v12 = 17;
LABEL_10:
    *v7 = (_DWORD)v122 - (_DWORD)__s;
    goto LABEL_84;
  }
  HIDWORD(v115) = 0;
  if ( *__s == 40 )
  {
    v14 = 0;
    v90 = __s + 1;
    v96 = -1;
    v15 = __s;
    v16 = a2;
    v92 = 0;
    v94 = -1;
    while ( 1 )
    {
      if ( v15[1] != 42 )
      {
LABEL_78:
        v33 = v14;
        if ( (a2 & 0x10000) != 0 )
          goto LABEL_79;
        goto LABEL_81;
      }
      if ( !strncmp(v15 + 2, "UTF8)", 5u) )
        break;
      if ( !strncmp(v15 + 2, "UTF)", 4u) )
      {
        v14 += 6;
        goto LABEL_31;
      }
      if ( !strncmp(v15 + 2, "UCP)", 4u) )
      {
        v14 += 6;
        v16 |= 0x20000000u;
      }
      else if ( !strncmp(v15 + 2, "NO_AUTO_POSSESS)", 0x10u) )
      {
        v14 += 18;
        v16 |= 0x20000u;
      }
      else if ( !strncmp(v15 + 2, "NO_START_OPT)", 0xDu) )
      {
        v14 += 15;
        v16 |= 0x4000000u;
      }
      else if ( !strncmp(v15 + 2, "LIMIT_MATCH=", 0xCu) )
      {
        v19 = v14 + 14LL;
        v20 = (unsigned __int8)__s[v19];
        if ( (unsigned int)(v20 - 58) >= 0xFFFFFFF6 )
        {
          v21 = 0;
          v25 = &v90[v19];
          do
          {
            v21 = v20 + 10 * v21 - 48;
            v26 = (unsigned __int8)*v25++;
            v20 = v26;
            LODWORD(v19) = v19 + 1;
            v27 = (unsigned int)(v26 - 58) < 0xFFFFFFF6 || v21 > 0x19999998;
          }
          while ( !v27 );
        }
        else
        {
          v21 = 0;
        }
        if ( v20 != 41 )
          goto LABEL_78;
        v14 = v19 + 1;
        if ( v21 < v96 )
        {
          v92 |= 0x2000u;
          HIDWORD(v115) = v92;
          v96 = v21;
        }
      }
      else
      {
        if ( strncmp(v15 + 2, "LIMIT_RECURSION=", 0x10u) )
        {
          v17 = (unsigned __int8)v15[2];
          if ( v17 == 76 )
          {
            if ( v15[3] != 70 || v15[4] != 41 )
              goto LABEL_54;
            v18 = 0x200000;
LABEL_53:
            v28 = 5;
          }
          else
          {
            if ( v17 == 67 && v15[3] == 82 && v15[4] == 41 )
            {
              v18 = 0x100000;
              goto LABEL_53;
            }
LABEL_54:
            if ( !strncmp(v15 + 2, "CRLF)", 5u) )
            {
              v18 = 3145728;
              v28 = 7;
            }
            else if ( !strncmp(v15 + 2, "ANY)", 4u) )
            {
              v18 = 0x400000;
              v28 = 6;
            }
            else
            {
              if ( strncmp(v15 + 2, "ANYCRLF)", 8u) )
              {
                if ( !strncmp(v15 + 2, "BSR_ANYCRLF)", 0xCu) )
                {
                  v18 = 0x800000;
                }
                else
                {
                  if ( strncmp(v15 + 2, "BSR_UNICODE)", 0xCu) )
                    goto LABEL_78;
                  v18 = 0x1000000;
                }
                v14 += 14;
                v32 = v16 & 0xFE7FFFFF;
                goto LABEL_75;
              }
              v18 = 5242880;
              v28 = 10;
            }
          }
          v14 += v28;
          v32 = v16 & 0xFF8FFFFF;
LABEL_75:
          v16 = v18 | v32;
          goto LABEL_32;
        }
        v22 = v14 + 18LL;
        v23 = (unsigned __int8)__s[v22];
        if ( (unsigned int)(v23 - 58) >= 0xFFFFFFF6 )
        {
          v24 = 0;
          v29 = &v90[v22];
          do
          {
            v24 = v23 + 10 * v24 - 48;
            v30 = (unsigned __int8)*v29++;
            v23 = v30;
            LODWORD(v22) = v22 + 1;
          }
          while ( (unsigned int)(v30 - 58) >= 0xFFFFFFF6 && v24 <= 0x19999998 );
        }
        else
        {
          v24 = 0;
        }
        if ( v23 != 41 )
          goto LABEL_78;
        v14 = v22 + 1;
        if ( v24 < v94 )
        {
          v92 |= 0x4000u;
          v94 = v24;
          HIDWORD(v115) = v92;
        }
      }
LABEL_32:
      v15 = &__s[v14];
      if ( *v15 != 40 )
        goto LABEL_78;
    }
    v14 += 7;
LABEL_31:
    v16 |= 0x800u;
    goto LABEL_32;
  }
  v33 = 0;
  v94 = -1;
  v96 = -1;
  v16 = a2;
  if ( (a2 & 0x10000) != 0 )
  {
LABEL_79:
    if ( (v16 & 0x800) != 0 )
    {
      v12 = 78;
      goto LABEL_84;
    }
  }
LABEL_81:
  if ( (v16 & 0x2800) == 0x800 )
  {
    valid = _pcre_valid_utf(__s, 0xFFFFFFFFLL, v7);
    if ( valid )
    {
      v12 = 44;
      goto LABEL_84;
    }
  }
  if ( (v16 & 0x20000000) != 0 )
  {
    v12 = 67;
    goto LABEL_10;
  }
  if ( (~v16 & 0x1800000) == 0 )
  {
    v12 = 56;
    goto LABEL_10;
  }
  v38 = (v16 >> 20) & 7;
  v12 = 56;
  v93 = v16;
  if ( v38 > 2 )
  {
    if ( v38 == 3 )
    {
      v120 = 0x200000000LL;
      v121 = 2573;
    }
    else
    {
      if ( v38 == 4 )
      {
        v40 = 1;
      }
      else
      {
        if ( v38 != 5 )
          goto LABEL_10;
        v40 = 2;
      }
      LODWORD(v120) = v40;
    }
  }
  else
  {
    v39 = 10;
    if ( v38 )
    {
      if ( v38 == 1 )
      {
        v39 = 13;
      }
      else if ( v38 != 2 )
      {
        goto LABEL_10;
      }
    }
    v120 = (__int64)&_mh_execute_header;
    LOBYTE(v121) = v39;
  }
  v118 = 0;
  v109 = 0;
  v110 = 0;
  v119 = 0;
  v102 = v131;
  v103 = v131;
  v108 = &v130;
  v111 = xmmword_1006702D0;
  v106 = v131;
  v104 = __s;
  v114 = 0;
  v112 = 0;
  v113 = 0;
  LODWORD(v116) = 0;
  LODWORD(v115) = v16;
  v105 = &__s[strlen(__s)];
  v107 = 0;
  v41 = &__s[v33];
  v122 = v41;
  v123 = v131;
  v131[0] = -125;
  sub_1004A33EC(v16, &v123, &v122, &valid, 0, 0, 0, 0, &v126, &v128, &v125, &v127, 0, &v98, &v129);
  v12 = valid;
  if ( valid )
    goto LABEL_114;
  if ( v129 > 0x10000 )
  {
    v12 = 20;
    goto LABEL_10;
  }
  v86 = v41;
  v42 = v129 + HIDWORD(v110) * v110 + 64;
  v43 = pcre_malloc(v129 + HIDWORD(v110) * (int)v110 + 64LL);
  if ( !v43 )
  {
    v12 = 21;
    goto LABEL_10;
  }
  v13 = v43;
  *v43 = 1346589253;
  v43[1] = v42;
  *((_QWORD *)v43 + 1) = v115;
  v43[4] = v96;
  v43[5] = v94;
  v43[6] = 0;
  *((_WORD *)v43 + 17) = 64;
  v44 = v110;
  v45 = WORD2(v110);
  *((_WORD *)v43 + 18) = WORD2(v110);
  *((_WORD *)v43 + 19) = v44;
  if ( v11 == (char *)&_pcre_default_tables )
    v46 = 0;
  else
    v46 = v11;
  *((_QWORD *)v43 + 6) = v46;
  *((_QWORD *)v43 + 7) = 0;
  *((_QWORD *)v43 + 5) = 0;
  v47 = DWORD2(v111);
  DWORD2(v111) = 0;
  HIDWORD(v111) = v47;
  v114 = 0;
  LODWORD(v112) = 0;
  v87 = (unsigned __int8 *)v43 + (unsigned int)(unsigned __int16)v44 * v45 + 64;
  v103 = v87;
  v106 = v102;
  v107 = 0;
  v119 = 0;
  v109 = v43 + 16;
  v116 = 0;
  v117 = 0;
  v85 = v7;
  if ( v44 < 1 )
    goto LABEL_138;
  v48 = 0;
  v49 = (int *)v108;
  LODWORD(v110) = 0;
  v50 = v44;
  while ( 2 )
  {
    v51 = *(const void **)v49;
    v52 = v49[3];
    v53 = v49[2];
    v54 = v109;
    v95 = v49;
    v97 = v53 + 2;
    if ( v48 < 1 )
      goto LABEL_134;
    v89 = v49[3];
    v91 = v50;
    v55 = SHIDWORD(v110);
    v88 = (_WORD *)((char *)v109 + (unsigned int)v48 * (__int64)SHIDWORD(v110));
    v56 = v48 * HIDWORD(v110);
    while ( 1 )
    {
      v57 = memcmp(v51, v54 + 1, v53);
      if ( !v57 )
        break;
      if ( v57 < 0 )
        goto LABEL_132;
LABEL_130:
      v54 = (_WORD *)((char *)v54 + v55);
      v56 -= v55;
      if ( !--v48 )
      {
        v54 = v88;
        goto LABEL_133;
      }
    }
    if ( !*((_BYTE *)v54 + v97) )
      goto LABEL_130;
LABEL_132:
    memmove((char *)v54 + v55, v54, v56);
LABEL_133:
    v16 = v93;
    v52 = v89;
    v50 = v91;
LABEL_134:
    *v54 = bswap32(v52) >> 16;
    memcpy(v54 + 1, v51, v53);
    *((_BYTE *)v54 + v97) = 0;
    v48 = v110 + 1;
    LODWORD(v110) = v110 + 1;
    v49 = v95 + 4;
    v58 = __OFSUB__(v50--, 1);
    if ( !((v50 < 0) ^ v58 | (v50 == 0)) )
      continue;
    break;
  }
  if ( (int)v111 >= 21 )
    pcre_free(v108);
LABEL_138:
  v122 = v86;
  v123 = v87;
  *v87 = -125;
  sub_1004A33EC(v13[2], &v123, &v122, &valid, 0, 0, 0, 0, &v126, &v128, &v125, &v127, 0, &v98, 0);
  v59 = v112;
  *((_WORD *)v13 + 15) = WORD4(v111);
  v60 = HIDWORD(v115);
  *((_WORD *)v13 + 16) = WORD2(v112);
  *((_WORD *)v13 + 14) = v59;
  v13[3] = v60 | 1;
  if ( HIDWORD(v116) )
  {
    v125 = 0;
    v127 = -1;
  }
  v61 = (v16 >> 11) & 1;
  v12 = valid;
  if ( !valid )
  {
    if ( *v122 )
    {
      v12 = 22;
      valid = 22;
    }
    else
    {
      v12 = 0;
    }
  }
  v62 = v123;
  *v123 = 0;
  v63 = v62 + 1;
  v123 = v63;
  if ( v63 - v87 <= v129 )
  {
    if ( v106 <= v102 )
      goto LABEL_161;
    if ( !v12 )
    {
      v64 = v106;
      if ( v106 <= v102 )
      {
        v12 = 0;
      }
      else
      {
        bracket = 0;
        v66 = -1;
        while ( 1 )
        {
          v106 = v64 - 2;
          v67 = __rev16(*((unsigned __int16 *)v64 - 1));
          if ( !v67 || (v68 = &v87[v67], *(v68 - 1) != 117) )
          {
            v12 = 10;
            valid = 10;
            v16 = v93;
            goto LABEL_161;
          }
          v69 = __rev16(*(unsigned __int16 *)v68);
          if ( v69 != v66 )
          {
            bracket = _pcre_find_bracket(v87, v61, v69);
            v66 = v69;
          }
          if ( !bracket )
            break;
          v12 = 0;
          *(_WORD *)v68 = bswap32((_DWORD)bracket - (_DWORD)v87) >> 16;
          v64 = v106;
          v16 = v93;
          if ( v106 <= v102 )
            goto LABEL_160;
        }
        v12 = 53;
        v16 = v93;
      }
    }
    goto LABEL_160;
  }
  v12 = 23;
  valid = 23;
  if ( v106 > v102 )
LABEL_160:
    valid = v12;
LABEL_161:
  if ( SDWORD1(v111) > 4096 )
    pcre_free(v102);
  v102 = 0;
  if ( !v12 )
  {
    if ( *((unsigned __int16 *)v13 + 16) <= (unsigned int)*((unsigned __int16 *)v13 + 15) )
    {
      v12 = 0;
    }
    else
    {
      v12 = 15;
      valid = 15;
    }
  }
  if ( !(v12 | v16 & 0x20000) )
    sub_1004A3934(v87, v61, &v98);
  if ( v12 || !HIDWORD(v117) )
  {
LABEL_179:
    if ( v12 )
      goto LABEL_180;
  }
  else
  {
    v70 = _pcre_find_bracket(v87, v61, -1);
    if ( v70 )
    {
      v71 = v70;
      while ( 1 )
      {
        if ( !__rev16(*(unsigned __int16 *)(v71 + 1)) )
        {
          v72 = &v71[__rev16(*((unsigned __int16 *)v71 - 1))];
          v73 = *(v72 - 3);
          *(v72 - 3) = 0;
          v74 = sub_1004A3C60(v71, (v13[2] >> 11) & 1, 1, &v98, 0);
          *(v72 - 3) = v73;
          if ( v74 < 0 )
          {
            if ( v74 == -4 )
              v79 = 70;
            else
              v79 = 25;
            if ( v74 == -2 )
              v12 = 36;
            else
              v12 = v79;
LABEL_180:
            pcre_free(v13);
            v7 = v85;
LABEL_114:
            *v7 = (_DWORD)v122 - (_DWORD)__s;
            if ( v12 < 1 )
            {
              v34 = "no error";
              goto LABEL_91;
            }
LABEL_84:
            v34 = "no error";
            v35 = v12;
            while ( 1 )
            {
              while ( *(unsigned __int8 *)v34++ )
                ;
              if ( !*v34 )
                break;
              v27 = v35-- < 2;
              if ( v27 )
                goto LABEL_91;
            }
            v34 = "Error text not found (please report)";
LABEL_91:
            *a4 = v34;
            if ( a3 )
            {
              v13 = 0;
              *a3 = v12;
              return v13;
            }
            return 0;
          }
          if ( v74 > (int)v112 )
            LODWORD(v112) = v74;
          *(_WORD *)(v71 + 1) = bswap32(v74) >> 16;
        }
        v71 = _pcre_find_bracket(v71 + 3, v61, -1);
        if ( !v71 )
          goto LABEL_179;
      }
    }
  }
  v75 = v13[2];
  v76 = v87;
  if ( (v75 & 0x10) == 0 )
  {
    if ( (unsigned int)sub_1004A3F38(v87, 0, &v98, 0) )
    {
      v13[2] = v75 | 0x10;
    }
    else
    {
      v77 = v128;
      if ( v128 < 0 )
      {
        v78 = sub_1004A40B4(v87, &v128, 0);
        v77 = v128;
        if ( v128 < 0 )
        {
          v76 = v87;
          if ( (unsigned int)sub_1004A4270(v87, 0, &v98, 0, 0) )
            v13[3] |= 0x100u;
          goto LABEL_199;
        }
      }
      else
      {
        v78 = v126;
      }
      *((_WORD *)v13 + 12) = v78;
      if ( (v77 & 1) != 0 )
      {
        if ( (unsigned __int8)v99[v78] == v78 )
          v80 = v13[3];
        else
          v80 = v13[3] | 0x20;
      }
      else
      {
        v80 = v13[3];
      }
      v13[3] = v80 | 0x10;
      v76 = v87;
    }
  }
LABEL_199:
  v81 = v127;
  if ( (v127 & 0x80000000) == 0 && ((v127 & 2) != 0 || (v13[2] & 0x10) == 0) )
  {
    v82 = v125;
    v83 = (unsigned __int8)v125;
    *((_WORD *)v13 + 13) = (unsigned __int8)v125;
    if ( (v81 & 1) != 0 )
    {
      if ( v99[v83] == v82 )
        v84 = v13[3];
      else
        v84 = v13[3] | 0x80;
    }
    else
    {
      v84 = v13[3];
    }
    v13[3] = v84 | 0x40;
  }
  while ( !(unsigned int)sub_1004A4494(v76, v63, v61, &v98, 0) )
  {
    v76 += __rev16(*(unsigned __int16 *)(v76 + 1));
    if ( *v76 != 119 )
      return v13;
  }
  v13[3] |= 0x8000u;
  return v13;
}
