// _ssh_private_key_parse @ 0x1003ffc50
char *__fastcall ssh_private_key_parse(const void *a1, size_t a2, const char *a3)
{
  char *v3; // x20
  char *v7; // x0
  char *v8; // x19
  char *v9; // x0
  char *v10; // x20
  char *v11; // x0
  unsigned __int8 *v12; // x21
  size_t i; // x23
  int v14; // w8
  __int64 v16; // x0
  __int64 v17; // x21
  int v18; // w0
  __int64 *v19; // x0
  __int64 *v20; // x19
  __int64 v21; // x0
  char *v22; // x0
  unsigned __int64 v24; // x14
  _DWORD *v25; // x8
  __int64 v26; // x9
  unsigned int *v27; // x10
  unsigned int *v28; // x11
  __int64 v29; // x13
  unsigned int *v30; // x10
  __int64 v31; // x12
  unsigned int *v32; // x15
  unsigned int *v33; // x15
  unsigned int *v34; // x23
  __int64 *v35; // x21
  signed __int64 v36; // x24
  unsigned int v37; // w13
  int v38; // w11
  unsigned int *v40; // x11
  const void *v41; // x25
  unsigned __int64 v42; // x12
  size_t v43; // x26
  unsigned int *v44; // x10
  unsigned int v45; // w27
  __int64 v49; // x0
  __int64 v50; // x19
  __int64 v51; // x23
  __int64 v52; // x0
  __int64 v53; // x22
  int v54; // w8
  _DWORD *v55; // x0
  __int64 v56; // x26
  __int64 v57; // x25
  void *v58; // x0
  void *v59; // x24
  __int64 v60; // x0
  int v61; // w0
  __int64 *v62; // x22
  unsigned int *v63; // x22
  unsigned __int64 v64; // x21
  _DWORD *v65; // x26
  __int64 v66; // x28
  unsigned int *v67; // x25
  __int64 v69; // x9
  unsigned int *v70; // x8
  __int64 v71; // x0
  __int64 v72; // x8
  __int64 *v73; // x0
  __int64 v75; // x27
  __int64 v76; // x28
  __int64 v77; // x25
  __int64 v78; // x23
  __int64 v79; // x26
  __int64 v80; // x0
  __int64 v81; // x21
  bool v82; // zf
  __int64 v88; // x0
  size_t v89; // x0
  __int64 v90; // x7
  unsigned int *v91; // x0
  __int64 v92; // x0
  __int64 v93; // x25
  const char *v94; // x8
  unsigned int v95; // w26
  const char *v96; // x27
  __int64 v97; // x9
  unsigned int *v98; // x8
  __int64 v99; // x25
  char *v100; // x9
  unsigned int *v101; // x10
  void *v102; // x8
  __int64 *v104; // x0
  __int64 v105; // x0
  __int64 v106; // x0
  __int64 v107; // x28
  __int64 v108; // x0
  __int64 v109; // x27
  __int64 v110; // x0
  __int64 v111; // x0
  __int64 v112; // x0
  int v113; // w23
  __int64 *v114; // x0
  int v115; // w9
  __int64 v116; // [xsp+0h] [xbp-130h]
  __int64 v117; // [xsp+8h] [xbp-128h]
  __int64 v118; // [xsp+8h] [xbp-128h]
  __int64 v119; // [xsp+10h] [xbp-120h]
  __int64 v120; // [xsp+10h] [xbp-120h]
  __int64 v121; // [xsp+18h] [xbp-118h]
  __int128 v122; // [xsp+20h] [xbp-110h]
  __int64 v123; // [xsp+20h] [xbp-110h]
  void *v124; // [xsp+28h] [xbp-108h]
  void *v125; // [xsp+28h] [xbp-108h]
  __int64 *v126; // [xsp+28h] [xbp-108h]
  __int128 v127; // [xsp+30h] [xbp-100h] BYREF
  __int128 v128; // [xsp+40h] [xbp-F0h] BYREF
  __int128 v129; // [xsp+50h] [xbp-E0h] BYREF
  __int64 v130[2]; // [xsp+60h] [xbp-D0h] BYREF
  __int64 v131[12]; // [xsp+70h] [xbp-C0h] BYREF

  v3 = 0;
  if ( a1 && a2 )
  {
    v7 = (char *)malloc(a2 + 1);
    if ( !v7 )
      return 0;
    v8 = v7;
    memcpy(v7, a1, a2);
    v8[a2] = 0;
    v9 = strstr(v8, "-----BEGIN OPENSSH PRIVATE KEY-----");
    if ( v9 )
    {
      v10 = v9;
      v11 = strstr(v8, "-----END OPENSSH PRIVATE KEY-----");
      if ( v11 <= v10 )
      {
LABEL_187:
        v3 = 0;
        goto LABEL_188;
      }
      v12 = (unsigned __int8 *)(v10 + 35);
      for ( i = v11 - v10 - 35; ; --i )
      {
        v14 = *v12;
        if ( v14 != 13 && v14 != 10 )
          break;
        ++v12;
      }
      v22 = (char *)malloc(i);
      v3 = v22;
      if ( !v22 )
        goto LABEL_188;
      *((_QWORD *)&v128 + 1) = i;
      if ( (sub_1003FFABC(v12, i, v22, (char *)&v128 + 8) & 0x80000000) != 0 || *((_QWORD *)&v128 + 1) < 0xFu )
        goto LABEL_186;
      if ( *(_QWORD *)v3 != 0x2D6873736E65706FLL || *(_QWORD *)(v3 + 6) != 0x31762D79656B2D68LL )
        goto LABEL_186;
      if ( v3[14] )
        goto LABEL_186;
      if ( *((__int64 *)&v128 + 1) < 19 )
        goto LABEL_186;
      v24 = (unsigned __int64)&v3[*((_QWORD *)&v128 + 1)];
      v25 = v3 + 19;
      v26 = bswap32(*(_DWORD *)(v3 + 15));
      v27 = (unsigned int *)&v3[v26 + 19];
      if ( v27 > (unsigned int *)&v3[*((_QWORD *)&v128 + 1)] )
        goto LABEL_186;
      v28 = v27 + 1;
      if ( (unsigned __int64)(v27 + 1) > v24 )
        goto LABEL_186;
      v29 = bswap32(*v27);
      v30 = (unsigned int *)((char *)v28 + v29);
      if ( (unsigned __int64)v28 + v29 > v24 )
        goto LABEL_186;
      if ( (unsigned __int64)(v30 + 1) > v24 )
        goto LABEL_186;
      v31 = bswap32(*v30);
      v32 = (unsigned int *)((char *)v30 + v31 + 4);
      if ( (unsigned __int64)v32 > v24 )
        goto LABEL_186;
      if ( (unsigned __int64)(v32 + 1) > v24 )
        goto LABEL_186;
      if ( bswap32(*v32) != 1 )
        goto LABEL_186;
      if ( (unsigned __int64)(v32 + 2) > v24 )
        goto LABEL_186;
      v33 = (unsigned int *)((char *)v32 + bswap32(v32[1]) + 8);
      if ( (unsigned __int64)v33 > v24 )
        goto LABEL_186;
      v34 = v33 + 1;
      if ( (unsigned __int64)(v33 + 1) > v24 )
        goto LABEL_186;
      v35 = v131;
      v36 = bswap32(*v33);
      if ( (unsigned __int64)v34 + v36 > v24 )
        goto LABEL_186;
      *(_QWORD *)&v128 = (char *)v34 + v36;
      if ( (_DWORD)v26 == 4 && *v25 == 1701736302 )
      {
        v63 = 0;
LABEL_87:
        *(_QWORD *)&v128 = v34;
        if ( v36 <= 7 )
          goto LABEL_185;
        *(_QWORD *)&v128 = v34 + 1;
        if ( bswap32(*v34) != bswap32(v34[1]) )
          goto LABEL_185;
        if ( (unsigned __int64)v36 < 0xC )
          goto LABEL_185;
        v64 = (unsigned __int64)v34 + v36;
        v65 = v34 + 3;
        v66 = bswap32(v34[2]);
        v67 = (unsigned int *)((char *)v34 + v66 + 12);
        if ( v67 > (unsigned int *)((char *)v34 + v36) )
          goto LABEL_185;
        *(_QWORD *)&v128 = (char *)v34 + v66 + 12;
        *(_QWORD *)&v127 = calloc(1u, 0x10u);
        if ( !(_QWORD)v127 )
          goto LABEL_185;
        if ( (_DWORD)v66 == 7 )
        {
          if ( *v65 != 761820019 || *(unsigned int *)((char *)v34 + 15) != 1634955821 )
            goto LABEL_144;
          *(_DWORD *)v127 = 0;
          v75 = sub_100400E7C(&v128, (char *)v34 + v36);
          v76 = sub_100400E7C(&v128, (char *)v34 + v36);
          v77 = sub_100400E7C(&v128, (char *)v34 + v36);
          v78 = sub_100400E7C(&v128, (char *)v34 + v36);
          v79 = sub_100400E7C(&v128, v64);
          v80 = sub_100400E7C(&v128, v64);
          v81 = v80;
          if ( v75 )
            v82 = v76 == 0;
          else
            v82 = 1;
          if ( !v82 && v77 != 0 && v78 != 0 && v79 != 0 && v80 != 0 )
          {
            v104 = (__int64 *)malloc(8u);
            *(_QWORD *)(v127 + 8) = v104;
            v126 = v104;
            if ( v104 )
            {
              v105 = sub_100275748();
              *v126 = v105;
              if ( v105 )
              {
                sub_100276200(v105, v75, v76, v77);
                v106 = sub_1002762F8(*v126, v79, v81);
                v107 = sub_100251C08(v106);
                v123 = sub_100251C08(v107);
                v108 = sub_10025341C();
                v109 = v108;
                if ( v107 )
                {
                  if ( v123 )
                  {
                    if ( v108 )
                    {
                      v118 = sub_100251C08(v108);
                      v120 = sub_100251C08(v118);
                      if ( v118 )
                      {
                        if ( v120 )
                        {
                          v110 = ((__int64 (*)(void))sub_100251E64)();
                          v111 = sub_100251784(v118, v79, v110);
                          v112 = sub_100251E64(v111);
                          sub_100251784(v120, v81, v112);
                          sub_100253B08(0, v107, v77, v118, v109);
                          sub_100253B08(0, v123, v77, v120, v109);
                          sub_100251C98(v118);
                          sub_100251C98(v120);
                        }
                      }
                    }
                  }
                }
                sub_100253494(v109);
                sub_1002763C4(*v126, v107, v123, v78);
                goto LABEL_145;
              }
              sub_100251C98(v75);
              sub_100251C98(v76);
              sub_100251C98(v77);
              sub_100251C98(v78);
              sub_100251C98(v79);
              sub_100251C98(v81);
              free(v126);
            }
            else
            {
              sub_100251C98(v75);
              sub_100251C98(v76);
              sub_100251C98(v77);
              sub_100251C98(v78);
              sub_100251C98(v79);
              sub_100251C98(v81);
            }
            goto LABEL_144;
          }
          if ( v75 )
            sub_100251C98(v75);
          if ( v76 )
            sub_100251C98(v76);
          if ( v77 )
            sub_100251C98(v77);
          if ( v78 )
            sub_100251C98(v78);
          if ( v79 )
            sub_100251C98(v79);
        }
        else
        {
          if ( (_DWORD)v66 == 11 )
          {
            if ( *(_QWORD *)v65 == 0x353264652D687373LL && *(_QWORD *)((char *)v34 + 15) == 0x393135353264652DLL )
            {
              *(_DWORD *)v127 = 4;
              if ( (unsigned __int64)(v67 + 1) <= v64 )
              {
                v69 = bswap32(*v67);
                v70 = (unsigned int *)((char *)v67 + v69 + 4);
                if ( (unsigned __int64)v70 <= v64 )
                {
                  *(_QWORD *)&v128 = (char *)v67 + v69 + 4;
                  if ( (_DWORD)v69 == 32 )
                  {
                    v71 = (__int64)(v70 + 1);
                    if ( (unsigned __int64)(v70 + 1) <= v64 )
                    {
                      v72 = bswap32(*v70);
                      if ( v71 + v72 <= v64 )
                      {
                        *(_QWORD *)&v128 = v71 + v72;
                        if ( (_DWORD)v72 == 64 )
                        {
                          v73 = ssh_ed25519_new_priv(v71, 64);
                          *(_QWORD *)(v127 + 8) = v73;
                          if ( v73 )
                            goto LABEL_145;
                        }
                      }
                    }
                  }
                }
              }
              goto LABEL_184;
            }
          }
          else if ( (unsigned int)v66 < 0xB )
          {
LABEL_144:
            free((void *)v127);
            *(_QWORD *)&v127 = 0;
LABEL_145:
            sub_1003FFB34(v63, v36);
            free(v3);
            v3 = (char *)v127;
            goto LABEL_188;
          }
          if ( *(_QWORD *)v65 != 0x68732D6173646365LL || *(_QWORD *)((char *)v34 + 15) != 0x2D326168732D6173LL )
            goto LABEL_144;
          v94 = (const char *)(v67 + 1);
          if ( (unsigned __int64)(v67 + 1) <= v64 )
          {
            v97 = bswap32(*v67);
            if ( (unsigned __int64)&v94[v97] <= v64 )
              v67 = (unsigned int *)&v94[v97];
            else
              ++v67;
            *(_QWORD *)&v128 = v67;
            if ( (unsigned __int64)&v94[v97] <= v64 )
              v95 = v97;
            else
              v95 = 0;
            if ( (unsigned __int64)&v94[v97] <= v64 )
              v96 = v94;
            else
              v96 = 0;
          }
          else
          {
            v95 = 0;
            v96 = 0;
          }
          v98 = v67 + 1;
          if ( (unsigned __int64)(v67 + 1) <= v64 )
          {
            v100 = (char *)bswap32(*v67);
            v101 = (unsigned int *)&v100[(_QWORD)v98];
            if ( &v100[(_QWORD)v98] > (char *)v64 )
              v101 = v67 + 1;
            *(_QWORD *)&v128 = v101;
            if ( &v100[(_QWORD)v98] <= (char *)v64 )
              v99 = (__int64)(v67 + 1);
            else
              v99 = 0;
            if ( &v100[(_QWORD)v98] <= (char *)v64 )
              v102 = v100;
            else
              v102 = 0;
            v125 = v102;
          }
          else
          {
            v125 = 0;
            v99 = 0;
          }
          v81 = sub_100400E7C(&v128, (char *)v34 + v36);
          if ( v96 && (_DWORD)v66 == v95 + 11 && !memcmp((char *)v34 + 23, v96, v95) && v99 && v81 )
          {
            if ( !(unsigned int)ssh_ec_curve_from_name(v96, v95, (int *)&v127 + 3) )
            {
              v113 = sub_100252B30(v81, &v129);
              sub_100251C98(v81);
              v114 = ssh_ecdsa_key_from_priv(HIDWORD(v127), v99, (__int64)v125, (__int64)&v129, v113);
              *(_QWORD *)(v127 + 8) = v114;
              if ( v114 )
              {
                if ( HIDWORD(v127) == 715 )
                  v115 = 2;
                else
                  v115 = 3;
                if ( HIDWORD(v127) == 415 )
                  v115 = 1;
                *(_DWORD *)v127 = v115;
                goto LABEL_145;
              }
              goto LABEL_144;
            }
            goto LABEL_183;
          }
        }
        if ( !v81 )
        {
LABEL_184:
          free((void *)v127);
LABEL_185:
          sub_1003FFB34(v63, v36);
          goto LABEL_186;
        }
LABEL_183:
        sub_100251C98(v81);
        goto LABEL_184;
      }
      if ( !a3 || (_DWORD)v29 != 6 )
        goto LABEL_186;
      v37 = *v28;
      v38 = *((unsigned __int16 *)v28 + 2);
      if ( v37 != 2037539682 || v38 != 29808 )
        goto LABEL_186;
      if ( (unsigned int)v31 < 4 )
        goto LABEL_186;
      v40 = (unsigned int *)((char *)v30 + v31);
      v41 = v30 + 2;
      v42 = (unsigned __int64)v30 + v31 + 4;
      v43 = bswap32(v30[1]);
      v44 = (unsigned int *)((char *)v30 + v43 + 8);
      if ( (unsigned __int64)v44 > v42 )
        goto LABEL_186;
      if ( v44 > v40 )
        goto LABEL_186;
      v45 = bswap32(*v44);
      if ( v45 - 1025 <= 0xFFFFFBFF || (_DWORD)v26 != 10 )
        goto LABEL_186;
      if ( *(_QWORD *)v25 == 0x632D363532736561LL && *(_WORD *)(v3 + 27) == 29300 )
      {
        *(_QWORD *)&v127 = 48;
        v88 = sub_100267A34();
      }
      else
      {
        if ( *(_QWORD *)v25 != 0x632D363532736561LL || *(_WORD *)(v3 + 27) != 25442 )
        {
          if ( *(_QWORD *)v25 != 0x632D383231736561LL || *(_WORD *)(v3 + 27) != 29300 )
            goto LABEL_186;
          *(_QWORD *)&v127 = 32;
          *((_QWORD *)&v122 + 1) = sub_100267794();
          v35 = v130;
          goto LABEL_149;
        }
        *(_QWORD *)&v127 = 48;
        v88 = sub_1002679E0();
      }
      *((_QWORD *)&v122 + 1) = v88;
LABEL_149:
      v89 = strlen(a3);
      if ( !(unsigned int)ssh_bcrypt_pbkdf(
                            (__int64)a3,
                            v89,
                            v41,
                            v43,
                            (__int64)&v129,
                            v127,
                            v45,
                            v90,
                            v116,
                            v117,
                            v119,
                            v121,
                            v122,
                            v127,
                            v128,
                            v129,
                            v130[0],
                            v130[1],
                            v131[0],
                            v131[1],
                            v131[2],
                            v131[3],
                            v131[4],
                            v131[5],
                            v131[6]) )
      {
        v91 = (unsigned int *)malloc(v36);
        if ( v91 )
        {
          v63 = v91;
          v92 = sub_100265F9C(v91);
          if ( v92 )
          {
            v93 = v92;
            sub_1002675A8(v92, 0);
            *((_QWORD *)&v127 + 1) = 0;
            if ( (unsigned int)sub_100266724(v93, v124, 0, &v129, v35) == 1
              && (unsigned int)sub_100266E70(v93, v63, (char *)&v127 + 12, v34, v36) == 1
              && (unsigned int)sub_10026714C(v93, (char *)v63 + SHIDWORD(v127), (char *)&v127 + 8) == 1 )
            {
              sub_1002DC078(&v129, 48);
              sub_100266054(v93);
              v36 = SDWORD2(v127) + (__int64)SHIDWORD(v127);
              v34 = v63;
              goto LABEL_87;
            }
            sub_1002DC078(&v129, 48);
            sub_100266054(v93);
          }
          else
          {
            sub_1002DC078(&v129, 48);
          }
          sub_1002DC078(v63, v36);
          free(v63);
          goto LABEL_186;
        }
      }
      sub_1002DC078(&v129, 48);
LABEL_186:
      free(v3);
      goto LABEL_187;
    }
    v16 = sub_1002A3B50(v8, (int)a2);
    v3 = (char *)v16;
    if ( !v16 )
    {
LABEL_188:
      free(v8);
      return v3;
    }
    v17 = sub_1002E0AF4(v16, 0, sub_10040082C, a3);
    sub_1002A2E90(v3);
    free(v8);
    if ( !v17 )
      return 0;
    v3 = (char *)calloc(1u, 0x10u);
    if ( !v3 )
    {
LABEL_82:
      sub_1002CA1D0(v17);
      return v3;
    }
    v18 = sub_1002CA430(v17);
    if ( v18 != 949 )
    {
      if ( v18 != 408 )
      {
        if ( v18 != 6 )
          goto LABEL_84;
        v19 = (__int64 *)malloc(8u);
        *((_QWORD *)v3 + 1) = v19;
        if ( !v19 )
          goto LABEL_84;
        v20 = v19;
        v21 = sub_1002D2D14(v17);
        *v20 = v21;
        if ( !v21 )
        {
          free(v20);
LABEL_84:
          free(v3);
          sub_1002CA1D0(v17);
          return 0;
        }
        goto LABEL_82;
      }
      v49 = sub_1002CF098(v17);
      if ( !v49 )
        goto LABEL_84;
      v50 = v49;
      v51 = sub_100253984(v49);
      v52 = sub_100269A64();
      v53 = v52;
      switch ( (_DWORD)v52 )
      {
        case 0x19F:
          v54 = 1;
          break;
        case 0x2CC:
          v54 = 3;
          break;
        case 0x2CB:
          v54 = 2;
          break;
        default:
          goto LABEL_83;
      }
      *(_DWORD *)v3 = v54;
      v56 = sub_1002537C0(v50);
      v57 = sub_10026DC84(v51, v56, 4, 0, 0, 0);
      v58 = malloc(v57);
      if ( v58 )
      {
        v59 = v58;
        sub_10026DC84(v51, v56, 4, v58, v57, 0);
        v60 = sub_10026B930(v50);
        v61 = sub_100252B30(v60, &v129);
        v62 = ssh_ecdsa_key_from_priv(v53, (__int64)v59, v57, (__int64)&v129, v61);
        *((_QWORD *)v3 + 1) = v62;
        free(v59);
        sub_10026B530(v50);
        if ( !v62 )
          goto LABEL_84;
        goto LABEL_82;
      }
LABEL_83:
      sub_10026B530(v50);
      goto LABEL_84;
    }
    *(_DWORD *)v3 = 4;
    v55 = malloc(0x10u);
    *((_QWORD *)v3 + 1) = v55;
    if ( !v55 )
      goto LABEL_84;
    *(_QWORD *)v55 = v17;
    v55[2] = 1;
  }
  return v3;
}
