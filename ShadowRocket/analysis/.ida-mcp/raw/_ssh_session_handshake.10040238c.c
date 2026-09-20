// _ssh_session_handshake @ 0x10040238c size=0xee0
__int64 __fastcall ssh_session_handshake(__int64 a1)
{
  _DWORD *v2; // x28
  _QWORD *v3; // x27
  _QWORD *v4; // x21
  int v5; // w8
  __int64 v6; // x26
  __int64 v7; // x0
  __int64 v8; // x1
  __int64 v9; // x2
  __int64 v10; // x3
  __int64 v11; // x4
  __int64 v12; // x5
  __int64 v13; // x6
  __int64 v14; // x7
  int v15; // w8
  _QWORD *v16; // x0
  char *v17; // x8
  unsigned __int64 v18; // x8
  unsigned __int64 v19; // x9
  unsigned __int64 v20; // x11
  __int64 v21; // x10
  int v22; // w13
  int v24; // w8
  _BYTE *v25; // x26
  __int64 v26; // x2
  int v27; // w8
  size_t v28; // x23
  int v29; // w8
  const char *v30; // x22
  size_t v31; // x23
  size_t v32; // x25
  __int64 (__fastcall *v33)(_QWORD, char *, size_t); // x8
  unsigned __int64 v34; // x22
  __int64 v35; // x0
  __int128 v36; // q1
  __int128 v37; // q0
  __int128 v38; // q1
  __int128 v39; // q3
  __int128 v40; // q0
  __int128 v41; // q0
  __int128 v42; // q0
  __int128 v43; // q1
  __int128 v44; // q0
  __int128 v45; // q1
  __int128 v46; // q3
  int v47; // w0
  __int64 v48; // x0
  void *v49; // x0
  size_t v50; // x22
  unsigned __int64 v51; // x25
  void *v52; // x0
  char *v53; // x23
  __int64 v54; // x3
  __int64 v55; // x4
  __int64 v56; // x5
  __int64 v57; // x6
  __int64 v58; // x7
  unsigned __int64 v59; // x8
  void (__fastcall *v60)(_QWORD, __int64, _QWORD); // x8
  __int64 v61; // x9
  _BOOL4 is_aead; // w8
  __int64 v63; // x0
  __int64 v64; // x1
  int v65; // w0
  __int64 v66; // x0
  void *v67; // x0
  _BYTE *v68; // x0
  __int64 v69; // x2
  __int64 v70; // x3
  __int64 v71; // x4
  __int64 v72; // x5
  __int64 v73; // x6
  __int64 v74; // x7
  _DWORD *v75; // x22
  unsigned int v76; // w8
  __int64 *v77; // x0
  void *v78; // x0
  int v79; // w1
  void *v80; // x2
  __int64 *v81; // x0
  size_t *v82; // x1
  __int64 v83; // x22
  __int64 v84; // x0
  _BOOL4 v85; // w8
  __int64 v86; // x0
  int v87; // w8
  __int64 v88; // x0
  __int64 v89; // x0
  unsigned int *v90; // x23
  __int64 v91; // x23
  unsigned int v92; // t1
  unsigned __int64 v93; // x26
  unsigned __int64 v94; // x22
  int v95; // w8
  __int64 v96; // x1
  __int64 v97; // x26
  _BYTE *v98; // x0
  char *v99; // x23
  size_t v100; // x8
  size_t v101; // x26
  char *v102; // x0
  char *v103; // x23
  __int64 i; // x8
  __int64 v105; // x26
  __int64 v106; // x8
  __int64 v107; // x1
  __int128 v108; // q1
  __int64 v110; // [xsp+0h] [xbp-5D0h]
  size_t __n; // [xsp+8h] [xbp-5C8h]
  __int64 v112; // [xsp+10h] [xbp-5C0h]
  __int64 v113; // [xsp+18h] [xbp-5B8h]
  _QWORD *v114; // [xsp+20h] [xbp-5B0h]
  _BYTE **v115; // [xsp+28h] [xbp-5A8h]
  _OWORD *v116; // [xsp+30h] [xbp-5A0h]
  __int64 *v117; // [xsp+38h] [xbp-598h]
  size_t **v118; // [xsp+40h] [xbp-590h]
  _OWORD *v119; // [xsp+50h] [xbp-580h]
  __int128 *v120; // [xsp+60h] [xbp-570h]
  _OWORD *v121; // [xsp+68h] [xbp-568h]
  _OWORD *v122; // [xsp+70h] [xbp-560h]
  _OWORD *v123; // [xsp+78h] [xbp-558h]
  _OWORD *v124; // [xsp+80h] [xbp-550h]
  __int128 *v125; // [xsp+88h] [xbp-548h]
  _OWORD *v126; // [xsp+90h] [xbp-540h]
  _OWORD *v127; // [xsp+98h] [xbp-538h]
  __int64 v128; // [xsp+A0h] [xbp-530h]
  _OWORD *v129; // [xsp+A8h] [xbp-528h]
  _OWORD *v130; // [xsp+B0h] [xbp-520h]
  _OWORD *v131; // [xsp+B8h] [xbp-518h]
  _OWORD *v132; // [xsp+C0h] [xbp-510h]
  __int64 *v133; // [xsp+C8h] [xbp-508h]
  __int64 *v134; // [xsp+D0h] [xbp-500h]
  size_t v135; // [xsp+D8h] [xbp-4F8h] BYREF
  __int64 v136; // [xsp+E0h] [xbp-4F0h] BYREF
  size_t __size[17]; // [xsp+E8h] [xbp-4E8h] BYREF
  char __str[16]; // [xsp+170h] [xbp-460h] BYREF
  __int128 v139; // [xsp+180h] [xbp-450h]
  _BYTE v140[3]; // [xsp+195h] [xbp-43Bh] BYREF

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v2 = (_DWORD *)(a1 + 198912);
  v3 = (_QWORD *)(a1 + 198608);
  v4 = (_QWORD *)(a1 + 67416);
  v5 = *(_DWORD *)(a1 + 176);
  if ( !v5 )
  {
    v5 = 1;
    *(_DWORD *)(a1 + 176) = 1;
  }
  v133 = (__int64 *)(a1 + 1840);
  v134 = (__int64 *)(a1 + 1832);
  v128 = a1 + 1848;
  v129 = (_OWORD *)(a1 + 872);
  v130 = (_OWORD *)(a1 + 1272);
  v131 = (_OWORD *)(a1 + 1256);
  v126 = (_OWORD *)(a1 + 1560);
  v127 = (_OWORD *)(a1 + 1544);
  v132 = (_OWORD *)(a1 + 1352);
  v124 = (_OWORD *)(a1 + 1640);
  v125 = (__int128 *)(a1 + 1576);
  v122 = (_OWORD *)(a1 + 1704);
  v123 = (_OWORD *)(a1 + 1416);
  v120 = (__int128 *)(a1 + 1768);
  v121 = (_OWORD *)(a1 + 1480);
  v115 = (_BYTE **)(a1 + 1096);
  v116 = (_OWORD *)(a1 + 198864);
  v114 = (_QWORD *)(a1 + 1104);
  v118 = (size_t **)(a1 + 824);
  v117 = (__int64 *)(a1 + 832);
  v119 = (_OWORD *)(a1 + 744);
  while ( 1 )
  {
    while ( v5 <= 5 )
    {
      if ( v5 <= 2 )
      {
        if ( v5 == 1 )
        {
          if ( *v3 < v3[1] )
            goto LABEL_222;
          v30 = *(const char **)(a1 + 456);
          if ( !v30 || !*v30 )
            v30 = "SSH-2.0-ssh_session_1.0";
          snprintf(__str, 0x102u, "%s\r\n", v30);
          v31 = strlen(__str);
          strncpy((char *)(a1 + 196), v30, 0x100u);
          *(_QWORD *)(a1 + 464) = strlen(v30);
          v6 = sub_1004020BC(a1);
          if ( (_DWORD)v6 )
            goto LABEL_151;
          if ( !v31 )
          {
            v6 = 0;
            goto LABEL_153;
          }
          v32 = 0;
          while ( 1 )
          {
            v33 = *(__int64 (__fastcall **)(_QWORD, char *, size_t))(a1 + 8);
            if ( !v33 )
            {
              v6 = -1;
              goto LABEL_151;
            }
            v34 = v31 - v32;
            v35 = v33(*(_QWORD *)a1, &__str[v32], v31 - v32);
            v6 = v35;
            if ( v35 < 0 && v35 != -35 )
            {
              *(_DWORD *)(a1 + 192) = 1;
              v6 = -4;
              goto LABEL_151;
            }
            if ( v35 == -35 )
              break;
            if ( v35 < 0 )
            {
              if ( v35 != -2 )
                goto LABEL_151;
              break;
            }
            v32 += v35;
            if ( v32 >= v31 )
            {
              v6 = 0;
              goto LABEL_153;
            }
          }
          if ( *(_DWORD *)(a1 + 180) )
          {
            v6 = -2;
LABEL_151:
            if ( (_DWORD)v6 != -2 )
              goto LABEL_83;
            v6 = 4294967294LL;
LABEL_153:
            v27 = 2;
LABEL_154:
            *(_DWORD *)(a1 + 176) = v27;
            goto LABEL_83;
          }
          if ( v34 <= 0x10040 )
          {
            memcpy((void *)(a1 + 133008), &__str[v32], v31 - v32);
            v6 = 0;
            *v3 = 0;
            v3[1] = v34;
            goto LABEL_153;
          }
          v6 = 0xFFFFFFFFLL;
          goto LABEL_83;
        }
        if ( v5 != 2 )
          return 0xFFFFFFFFLL;
        v7 = sub_100405C78(a1, *(_QWORD *)(a1 + 728) + 1LL);
        if ( (_DWORD)v7 )
          goto LABEL_82;
        while ( 1 )
        {
          v18 = v4[1] - *v4;
          v19 = *(_QWORD *)(a1 + 728);
          if ( v19 < v18 && v19 <= 0xFE )
            break;
LABEL_40:
          *(_QWORD *)(a1 + 728) = v18;
          v6 = sub_100405C78(a1, v18 + 1);
          if ( (_DWORD)v6 )
            goto LABEL_83;
        }
        v20 = v19 - 1;
        v21 = a1 + *v4;
        while ( 1 )
        {
          v22 = *(unsigned __int8 *)(v21 + v20 + 1877);
          *(_BYTE *)(a1 + v20 + 473) = v22;
          if ( v20 != -1 && *(_BYTE *)(v21 + v20 + 1876) == 13 && v22 == 10 )
            break;
          if ( v19 <= 0xFD )
          {
            ++v19;
            ++v20;
            if ( v19 < v18 )
              continue;
          }
          goto LABEL_40;
        }
        *(_QWORD *)(a1 + 728) = v20;
        *(_BYTE *)(a1 + v20 + 472) = 0;
        *v4 += v20 + 2;
        if ( !strncmp((const char *)(a1 + 472), "SSH-", 4u) )
        {
          v60 = *(void (__fastcall **)(_QWORD, __int64, _QWORD))(a1 + 32);
          if ( v60 )
            v60(*(_QWORD *)a1, a1 + 472, *(_QWORD *)(a1 + 728));
          v6 = 0;
          v24 = 3;
          goto LABEL_110;
        }
        v6 = 4294967291LL;
        v24 = 12;
        goto LABEL_112;
      }
      if ( v5 != 3 )
      {
        if ( v5 != 4 )
        {
          v7 = sub_100402188(a1);
          if ( (_DWORD)v7 )
            goto LABEL_82;
          v7 = sub_1004020BC(a1);
          if ( (_DWORD)v7 )
            goto LABEL_82;
          __str[0] = 30;
          v15 = *(_DWORD *)(a1 + 816);
          if ( v15 == 2 )
          {
            v76 = *(_DWORD *)(a1 + 840) - 4;
            if ( v76 > 2 )
              goto LABEL_173;
            v77 = ssh_ecdh_new(dword_10065B1AC[v76]);
            *(_QWORD *)(a1 + 808) = v77;
            if ( !v77 )
              goto LABEL_155;
            if ( (unsigned int)ssh_ecdh_get_public_key(v77, (__int64)__size, &v136) )
            {
              ssh_ecdh_free(*(_QWORD **)(a1 + 808));
              *(_QWORD *)(a1 + 808) = 0;
LABEL_173:
              v6 = 0xFFFFFFFFLL;
              goto LABEL_83;
            }
            v83 = v136;
            *(_DWORD *)&__str[1] = bswap32(v136);
            v82 = __size;
          }
          else
          {
            if ( v15 == 1 )
            {
              v16 = ssh_x25519_init(v7, v8, v9, v10, v11, v12, v13, v14, v110, __n);
              *(_QWORD *)(a1 + 800) = v16;
              if ( !v16 )
                goto LABEL_155;
              ssh_x25519_get_pubkey((__int64)v16, (__int64)&__str[5]);
              *(_DWORD *)&__str[1] = 0x20000000;
              v17 = v140;
              goto LABEL_144;
            }
            if ( *(_DWORD *)(a1 + 840) == 2 )
              v78 = &unk_10065AE90;
            else
              v78 = &unk_10065B091;
            if ( *(_DWORD *)(a1 + 840) == 2 )
              v79 = 512;
            else
              v79 = 256;
            if ( *(_DWORD *)(a1 + 840) == 2 )
              v80 = &unk_10065B090;
            else
              v80 = &unk_10065B191;
            v81 = ssh_dh_init((__int64)v78, v79, (__int64)v80, 1);
            *(_QWORD *)(a1 + 792) = v81;
            if ( !v81 )
            {
LABEL_155:
              v6 = 4294967293LL;
              goto LABEL_83;
            }
            ssh_dh_generate_keypair(v81, v118, v117);
            v82 = *v118;
            v83 = *v117;
            *(_DWORD *)&__str[1] = bswap32(*v117);
          }
          __memcpy_chk(&__str[5], v82, v83, 1019);
          v17 = &__str[v83 + 5];
LABEL_144:
          v84 = sub_100401CA4(a1, __str, v17 - __str);
          v6 = v84;
          if ( !(_DWORD)v84 || (_DWORD)v84 == -2 )
          {
            v27 = 6;
            goto LABEL_154;
          }
          goto LABEL_83;
        }
        v7 = sub_1004035F8(a1, __str, __size);
        if ( (_DWORD)v7 )
          goto LABEL_82;
        if ( v2[3] )
        {
          if ( !__size[0] || **(_BYTE **)__str != 20 )
          {
            v6 = 4294967291LL;
            v24 = 49;
            goto LABEL_112;
          }
LABEL_89:
          v6 = sub_100405D64(a1, *(int *)__str, __size[0]);
          if ( (_DWORD)v6 )
            goto LABEL_83;
          v24 = 5;
LABEL_110:
          v61 = 176;
LABEL_113:
          *(_DWORD *)(a1 + v61) = v24;
          goto LABEL_83;
        }
        if ( __size[0] && **(_BYTE **)__str == 20 )
          goto LABEL_89;
        v6 = 4294967291LL;
        v24 = 20;
LABEL_112:
        v61 = 192;
        goto LABEL_113;
      }
      if ( *v3 < v3[1] )
        goto LABEL_222;
      v25 = *(_BYTE **)(a1 + 760);
      if ( v25 )
      {
        v26 = *(_QWORD *)(a1 + 768);
      }
      else
      {
        v7 = sub_100402188(a1);
        if ( (_DWORD)v7 )
          goto LABEL_82;
        v7 = sub_1004020BC(a1);
        if ( (_DWORD)v7 )
          goto LABEL_82;
        v68 = malloc(0x4D5u);
        if ( v68 )
        {
          v25 = v68;
          v75 = v68 + 350;
          *v68 = 20;
          ssh_random((__int64)v119, 0x10u, v69, v70, v71, v72, v73, v74, v110);
          *(_OWORD *)(v25 + 1) = *v119;
          *(_DWORD *)(v25 + 17) = -603979776;
          strcpy(
            v25 + 21,
            "curve25519-sha256,curve25519-sha256@libssh.org,ecdh-sha2-nistp256,ecdh-sha2-nistp384,ecdh-sha2-nistp521,diff"
            "ie-hellman-group16-sha512,diffie-hellman-group14-sha256,diffie-hellman-group14-sha1,kex-strict-c-v00@openssh.com");
          v25[242] = 0;
          *(_WORD *)(v25 + 243) = 26880;
          qmemcpy(
            v25 + 245,
            "ssh-ed25519,ecdsa-sha2-nistp256,ecdsa-sha2-nistp384,ecdsa-sha2-nistp521,rsa-sha2-512,rsa-sha2-256,ssh-rsa",
            105);
          *v75 = -570425344;
          strcpy(
            v25 + 354,
            "aes128-gcm@openssh.com,aes256-gcm@openssh.com,chacha20-poly1305@openssh.com,aes256-ctr,aes192-ctr,aes128-ctr"
            ",aes256-cbc,rijndael-cbc@lysator.liu.se,aes192-cbc,aes128-cbc,blowfish-cbc,arcfour128,arcfour,cast128-cbc,3des-cbc");
          v25[577] = 0;
          *((_WORD *)v25 + 289) = -8704;
          qmemcpy(
            v25 + 580,
            "aes128-gcm@openssh.com,aes256-gcm@openssh.com,chacha20-poly1305@openssh.com,aes256-ctr,aes192-ctr,aes128-ctr"
            ",aes256-cbc,rijndael-cbc@lysator.liu.se,aes192-cbc,aes128-cbc,blowfish-cbc,arcfour128,arcfour,cast128-cbc,3des-cbc",
            222);
          v75[113] = -956301312;
          qmemcpy(
            v25 + 806,
            "hmac-sha2-256,hmac-sha2-256-etm@openssh.com,hmac-sha2-512,hmac-sha2-512-etm@openssh.com,hmac-sha1,hmac-sha1-"
            "etm@openssh.com,hmac-sha1-96,hmac-md5,hmac-md5-96,hmac-ripemd160,hmac-ripemd160@openssh.com",
            199);
          *(_DWORD *)((char *)v75 + 655) = -956301312;
          strcpy(
            v25 + 1009,
            "hmac-sha2-256,hmac-sha2-256-etm@openssh.com,hmac-sha2-512,hmac-sha2-512-etm@openssh.com,hmac-sha1,hmac-sha1-"
            "etm@openssh.com,hmac-sha1-96,hmac-md5,hmac-md5-96,hmac-ripemd160,hmac-ripemd160@openssh.com");
          v25[1209] = 0;
          *((_WORD *)v25 + 605) = 1024;
          *((_DWORD *)v25 + 303) = 1701736302;
          *((_DWORD *)v25 + 304) = 0x4000000;
          *((_DWORD *)v25 + 305) = 1701736302;
          *((_QWORD *)v25 + 153) = 0;
          *(_QWORD *)(v25 + 1229) = 0;
          *(_QWORD *)(a1 + 760) = v25;
          v26 = 1237;
          *(_QWORD *)(a1 + 768) = 1237;
        }
        else
        {
          v25 = *(_BYTE **)(a1 + 760);
          *(_QWORD *)(a1 + 768) = 0;
          if ( !v25 )
          {
            v6 = 4294967293LL;
            goto LABEL_223;
          }
          v26 = 0;
        }
      }
      v7 = sub_100401CA4(a1, v25, v26);
      if ( (_DWORD)v7 )
        goto LABEL_82;
      if ( *v2 )
      {
        if ( v2[2] )
          v5 = 4;
        else
          v5 = 5;
      }
      else
      {
        v5 = 4;
      }
LABEL_119:
      *(_DWORD *)(a1 + 176) = v5;
    }
    if ( v5 > 8 )
      break;
    if ( v5 == 6 )
    {
      v7 = sub_1004035F8(a1, __size, &v136);
      if ( (_DWORD)v7 )
        goto LABEL_82;
      v28 = __size[0];
      if ( v2[3] )
      {
        if ( !v136 || *(_BYTE *)__size[0] != 31 )
        {
LABEL_65:
          v29 = 49;
          goto LABEL_116;
        }
      }
      else if ( !v136 || *(_BYTE *)__size[0] != 31 )
      {
        v29 = 25;
        goto LABEL_116;
      }
      if ( (unsigned __int64)(v136 - 1) < 4 )
        goto LABEL_117;
      v50 = bswap32(*(_DWORD *)(__size[0] + 1));
      v51 = v136 - 5 - v50;
      if ( v136 - 5 < v50 )
        goto LABEL_105;
      v52 = malloc(v50);
      *(_QWORD *)(a1 + 1048) = v52;
      if ( !v52 )
      {
        v6 = 4294967293LL;
        goto LABEL_83;
      }
      v53 = (char *)(v28 + 5);
      memcpy(v52, v53, v50);
      *(_QWORD *)(a1 + 1056) = v50;
      v59 = v51 - 4;
      if ( v51 < 4 )
      {
LABEL_105:
        v6 = 4294967291LL;
        goto LABEL_83;
      }
      v90 = (unsigned int *)&v53[v50];
      v92 = *v90;
      v91 = (__int64)(v90 + 1);
      v93 = bswap32(v92);
      v94 = v59 - v93;
      if ( v59 < v93 )
        goto LABEL_117;
      v95 = *(_DWORD *)(a1 + 816);
      if ( v95 != 2 )
      {
        if ( v95 != 1 )
        {
          if ( (unsigned int)ssh_dh_compute_secret(*(_QWORD **)(a1 + 792), v91, v93, v115, v114) )
            goto LABEL_173;
          goto LABEL_215;
        }
        if ( v93 != 32 )
          goto LABEL_117;
        if ( (unsigned int)ssh_x25519_compute_secret(
                             *(_QWORD **)(a1 + 800),
                             v91,
                             (__int64)__str,
                             v54,
                             v55,
                             v56,
                             v57,
                             v58,
                             v110,
                             __n) )
        {
          v6 = 0xFFFFFFFFLL;
          goto LABEL_183;
        }
        v113 = v91;
        v102 = (char *)malloc(0x21u);
        *v115 = v102;
        if ( !v102 )
        {
          v6 = 4294967293LL;
LABEL_183:
          v96 = 32;
LABEL_188:
          sub_1002DC078(__str, v96);
          goto LABEL_83;
        }
        v103 = v102;
        v112 = 32;
        if ( __str[0] < 0 )
        {
          *v102 = 0;
          v108 = v139;
          *(_OWORD *)(v102 + 1) = *(_OWORD *)__str;
          *(_OWORD *)(v102 + 17) = v108;
          v106 = 33;
        }
        else
        {
          for ( i = 0; i != 31; ++i )
          {
            if ( __str[i] )
              break;
          }
          v105 = 32 - i;
          __memcpy_chk(v102, &__str[i], 32 - i, 33);
          *v114 = v105;
          if ( (*v103 & 0x80000000) == 0 )
            goto LABEL_213;
          __memmove_chk(v103 + 1, v103, v105, 32);
          **v115 = 0;
          v106 = *v114 + 1LL;
        }
        *v114 = v106;
LABEL_213:
        v107 = 32;
        goto LABEL_214;
      }
      if ( (unsigned int)ssh_ecdh_compute_secret(*(_QWORD **)(a1 + 808), v91, v93, (__int64)__str, &v135) )
      {
        v6 = 0xFFFFFFFFLL;
LABEL_187:
        v96 = 66;
        goto LABEL_188;
      }
      v112 = v93;
      v113 = v91;
      __n = v135;
      v97 = v135 + 1;
      v98 = malloc(v135 + 1);
      *v115 = v98;
      if ( !v98 )
      {
        v6 = 4294967293LL;
        goto LABEL_187;
      }
      v99 = v98;
      if ( __str[0] < 0 )
      {
        *v98 = 0;
        memcpy(v98 + 1, __str, __n);
      }
      else
      {
        v100 = 0;
        if ( __n != 1 )
        {
          while ( !__str[v100] )
          {
            if ( __n - 1 == ++v100 )
            {
              v100 = __n - 1;
              break;
            }
          }
        }
        v101 = __n - v100;
        memcpy(v98, &__str[v100], __n - v100);
        *v114 = v101;
        if ( (*v99 & 0x80000000) == 0 )
          goto LABEL_209;
        memmove(v99 + 1, v99, v101);
        **v115 = 0;
        v97 = *v114 + 1LL;
      }
      *v114 = v97;
LABEL_209:
      v107 = 66;
LABEL_214:
      sub_1002DC078(__str, v107);
      v93 = v112;
      v91 = v113;
LABEL_215:
      v7 = sub_100406350(a1, v91, v93);
      if ( (_DWORD)v7 )
        goto LABEL_82;
      if ( v94 < 4 || v94 - 4 < bswap32(*(_DWORD *)(v91 + v93)) )
        goto LABEL_117;
      v7 = sub_100406534(a1, v91 + v93 + 4);
      if ( (_DWORD)v7 )
        goto LABEL_82;
      v6 = sub_1004069F0(a1);
      if ( !(_DWORD)v6 )
        *(_DWORD *)(a1 + 176) = 7;
      goto LABEL_83;
    }
    if ( v5 != 7 )
    {
      v6 = sub_1004035F8(a1, __str, __size);
      if ( (_DWORD)v6 )
        goto LABEL_83;
      if ( v2[3] )
      {
        if ( !__size[0] || **(_BYTE **)__str != 21 )
          goto LABEL_65;
        *(_DWORD *)(a1 + 1872) = 0;
LABEL_93:
        if ( *v2 )
        {
          sub_100405BB8(v134, *(unsigned int *)(a1 + 848));
          sub_100405BB8(v133, *(unsigned int *)(a1 + 852));
          *(_QWORD *)v128 = 0;
          *(_QWORD *)(v128 + 8) = 0;
          *(_DWORD *)(v128 + 16) = 0;
        }
        if ( *(_DWORD *)(a1 + 896) )
        {
          *(_OWORD *)(a1 + 848) = *v129;
          *(_QWORD *)(a1 + 864) = *(_QWORD *)(a1 + 888);
          v36 = *(_OWORD *)(a1 + 976);
          *(_OWORD *)(a1 + 912) = *(_OWORD *)(a1 + 960);
          *(_OWORD *)(a1 + 928) = v36;
          *(_OWORD *)(a1 + 944) = *(_OWORD *)(a1 + 992);
          *v131 = *v127;
          *v130 = *v126;
          v37 = *v125;
          v38 = v125[1];
          v39 = v125[3];
          *(_OWORD *)(a1 + 1320) = v125[2];
          *(_OWORD *)(a1 + 1336) = v39;
          *(_OWORD *)(a1 + 1288) = v37;
          *(_OWORD *)(a1 + 1304) = v38;
          v40 = v124[3];
          v132[2] = v124[2];
          v132[3] = v40;
          v41 = v124[1];
          *v132 = *v124;
          v132[1] = v41;
          v42 = v122[3];
          v123[2] = v122[2];
          v123[3] = v42;
          v43 = v122[1];
          *v123 = *v122;
          v123[1] = v43;
          v44 = *v120;
          v45 = v120[1];
          v46 = v120[3];
          v121[2] = v120[2];
          v121[3] = v46;
          *v121 = v44;
          v121[1] = v45;
          sub_100405C18(a1);
          *(_DWORD *)(a1 + 896) = 0;
          *(_OWORD *)(a1 + 960) = 0u;
          *(_OWORD *)(a1 + 976) = 0u;
          *(_OWORD *)(a1 + 992) = 0u;
        }
        v47 = *(_DWORD *)(a1 + 848);
        if ( v47 == 9 )
        {
          v48 = ssh_cipher_key_len(9u);
          v49 = ssh_chachapoly_init(a1 + 1288, v48);
        }
        else
        {
          is_aead = ssh_cipher_is_aead(v47);
          v63 = *(unsigned int *)(a1 + 848);
          v64 = a1 + 1288;
          if ( !is_aead )
          {
            v88 = ssh_cipher_init(v63, v64, v131, 1);
            *v134 = v88;
            if ( !v88 )
            {
              v87 = 28;
              goto LABEL_172;
            }
            goto LABEL_123;
          }
          v49 = ssh_aead_init(v63, v64, 1);
        }
        *v134 = (__int64)v49;
        if ( !v49 )
        {
          v87 = 27;
          goto LABEL_172;
        }
LABEL_123:
        v65 = *(_DWORD *)(a1 + 852);
        if ( v65 == 9 )
        {
          v66 = ssh_cipher_key_len(9u);
          v67 = ssh_chachapoly_init((__int64)v132, v66);
        }
        else
        {
          v85 = ssh_cipher_is_aead(v65);
          v86 = *(unsigned int *)(a1 + 852);
          if ( !v85 )
          {
            v89 = ssh_cipher_init(v86, v132, v130, 0);
            *v133 = v89;
            if ( v89 )
            {
LABEL_159:
              *(_DWORD *)(a1 + 1864) = 1;
              v6 = 0;
              if ( *v2 )
              {
                *v2 = 0;
                v2[2] = 0;
                *v116 = 0u;
                v116[1] = 0u;
                v27 = v2[1];
              }
              else
              {
                v27 = 10;
              }
              goto LABEL_154;
            }
            v87 = 30;
            goto LABEL_172;
          }
          v67 = ssh_aead_init(v86, (__int64)v132, 0);
        }
        *v133 = (__int64)v67;
        if ( v67 )
          goto LABEL_159;
        v87 = 29;
LABEL_172:
        *(_DWORD *)(a1 + 192) = v87;
        sub_100401EA8(a1);
        goto LABEL_173;
      }
      if ( __size[0] && **(_BYTE **)__str == 21 )
        goto LABEL_93;
      v29 = 26;
LABEL_116:
      *(_DWORD *)(a1 + 192) = v29;
LABEL_117:
      v6 = 4294967291LL;
      goto LABEL_83;
    }
    if ( *v3 < v3[1] )
      goto LABEL_222;
    __str[0] = 21;
    v6 = sub_100401CA4(a1, __str, 1);
    if ( !(_DWORD)v6 )
    {
      if ( v2[3] )
        *(_DWORD *)(a1 + 1868) = 0;
      v27 = 8;
      goto LABEL_154;
    }
LABEL_83:
    if ( (_DWORD)v6 )
    {
      if ( (_DWORD)v6 == -2 )
      {
LABEL_222:
        v6 = 4294967294LL;
        if ( !*(_DWORD *)(a1 + 180) )
          return v6;
      }
LABEL_223:
      *(_DWORD *)(a1 + 176) = 15;
      return v6;
    }
    v5 = *(_DWORD *)(a1 + 176);
  }
  if ( v5 == 10 )
  {
    v7 = sub_10040326C(a1);
LABEL_82:
    v6 = v7;
    goto LABEL_83;
  }
  if ( v5 == 11 )
  {
    v7 = sub_100403594(a1);
    if ( (_DWORD)v7 )
      goto LABEL_82;
    *(_DWORD *)(a1 + 188) = 1;
    v5 = 9;
    goto LABEL_119;
  }
  if ( v5 != 9 )
    return 0xFFFFFFFFLL;
  return 0;
}