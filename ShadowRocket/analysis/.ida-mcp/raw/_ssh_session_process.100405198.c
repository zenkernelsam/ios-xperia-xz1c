// _ssh_session_process @ 0x100405198 size=0x844
__int64 __fastcall ssh_session_process(_QWORD *a1)
{
  unsigned int v2; // w8
  bool v3; // cc
  int v4; // w8
  __int64 v6; // x20
  __int64 v8; // x0
  unsigned __int64 v9; // x22
  unsigned __int8 *v10; // x20
  unsigned int v11; // w8
  size_t v12; // x24
  unsigned __int64 v13; // x25
  int v14; // w0
  size_t v15; // x2
  unsigned int v16; // w20
  __int64 v17; // x0
  unsigned int v18; // w8
  int v19; // w9
  int v20; // w8
  size_t v21; // x23
  unsigned __int64 v22; // x26
  __int64 v23; // x0
  unsigned int *v24; // x0
  void (__fastcall *v25)(_QWORD, _QWORD, _QWORD); // x9
  __int64 v26; // x1
  const char *v27; // x2
  __int64 v28; // x8
  __int64 v29; // x3
  unsigned int v30; // w21
  unsigned int v31; // w22
  unsigned int v32; // w20
  unsigned int *v33; // x0
  unsigned int v34; // w8
  void (__fastcall *v35)(_QWORD, _QWORD, __int64, _QWORD); // x9
  char *v36; // x21
  unsigned __int8 *v37; // x2
  size_t v38; // x21
  __int64 v39; // x0
  unsigned int *v40; // x22
  unsigned int v41; // w8
  __int64 v42; // x20
  __int64 v43; // x0
  int v44; // w8
  void (__fastcall *v45)(_QWORD, __int64, _QWORD, _QWORD); // x9
  __int64 v46; // x8
  char *v47; // x20
  char *v48; // x0
  int v49; // w23
  unsigned int (__fastcall *v50)(_QWORD, char *, _QWORD, __int64, __int64); // x8
  __int64 v51; // x4
  __int64 v52; // x3
  char v53; // w8
  unsigned __int8 *v54; // x24
  char *v55; // x0
  unsigned __int8 *v56; // x8
  int v57; // w24
  int v58; // w10
  int v59; // w27
  int v60; // w28
  unsigned __int8 *v61; // x8
  unsigned int v62; // w20
  unsigned int v63; // w11
  unsigned __int8 *v64; // x8
  unsigned __int8 *v65; // x3
  __int64 v66; // x4
  unsigned int (__fastcall *v67)(_QWORD, char *, _QWORD, unsigned __int8 *, __int64, __int64 *); // x8
  unsigned int v68; // w26
  unsigned int v69; // w23
  unsigned int *v70; // x0
  unsigned int *v71; // x22
  __int64 v72; // x1
  unsigned int v73; // w9
  unsigned int v74; // w9
  char v75; // w8
  void (__fastcall *v76)(_QWORD, __int64, const char *, __int64); // x8
  __int64 v77; // x0
  char *v78; // x0
  __int64 v79; // x23
  unsigned int v80; // w8
  void (__fastcall *v81)(_QWORD, _QWORD, __int64, _QWORD); // x8
  char v82; // [xsp+4h] [xbp-8Ch]
  __int64 v83; // [xsp+8h] [xbp-88h] BYREF
  unsigned __int64 v84; // [xsp+10h] [xbp-80h] BYREF
  unsigned __int8 *v85; // [xsp+18h] [xbp-78h] BYREF
  char __src; // [xsp+27h] [xbp-69h] BYREF
  __int64 v87; // [xsp+28h] [xbp-68h]
  __int64 v88; // [xsp+30h] [xbp-60h]

  if ( !a1 )
    return 0xFFFFFFFFLL;
  v2 = *((_DWORD *)a1 + 44);
  v3 = v2 > 0xF;
  v4 = (1 << v2) & 0xC200;
  if ( !v3 && v4 != 0 )
  {
    if ( *((unsigned __int8 *)a1 + 198769) > 7u )
      return 4294967294LL;
    v8 = sub_1004035F8(a1, &v85, &v84);
    if ( (_DWORD)v8 == -2 )
      return 0;
    v6 = v8;
    if ( (_DWORD)v8 )
      return v6;
    v9 = v84;
    if ( v84 )
    {
      v10 = v85;
      v11 = *v85;
      if ( v11 <= 0x5A )
      {
        if ( *v85 <= 0x50u )
        {
          switch ( v11 )
          {
            case 1u:
              if ( v84 < 5 )
              {
                v26 = 0;
                v29 = 0;
                v27 = "";
              }
              else
              {
                v26 = bswap32(*(_DWORD *)(v85 + 1));
                v27 = "";
                if ( v84 < 9 )
                {
                  v29 = 0;
                }
                else
                {
                  v28 = bswap32(*(_DWORD *)(v85 + 5));
                  if ( v84 < (unsigned int)(v28 + 9) )
                  {
                    v29 = 0;
                  }
                  else
                  {
                    v27 = (const char *)(v85 + 9);
                    v29 = v28;
                  }
                }
              }
              v76 = (void (__fastcall *)(_QWORD, __int64, const char *, __int64))a1[10];
              if ( v76 )
                v76(*a1, v26, v27, v29);
              *((_DWORD *)a1 + 44) = 15;
              *((_DWORD *)a1 + 48) = 48;
              return 1;
            case 0x14u:
              v23 = sub_100405A80(a1, v85, v84);
              if ( !(_DWORD)v23 )
                return ssh_session_handshake((__int64)a1);
              return v23;
            case 0x50u:
              if ( v84 <= 5 || (v12 = bswap32(*(_DWORD *)(v85 + 1)), v13 = (unsigned int)(v12 + 6), v84 < v13) )
              {
                __src = 82;
                v14 = (int)a1;
                v15 = 1;
                goto LABEL_38;
              }
              v36 = strndup((const char *)v85 + 5, v12);
              v49 = v10[(unsigned int)(v12 + 5)];
              v50 = (unsigned int (__fastcall *)(_QWORD, char *, _QWORD, __int64, __int64))a1[11];
              if ( v50 )
              {
                if ( v9 <= v13 )
                  v51 = 0;
                else
                  v51 = v9 - v12 - 6;
                if ( v9 <= v13 )
                  v52 = 0;
                else
                  v52 = (__int64)&v10[v12 + 6];
                if ( v50(*a1, v36, v10[(unsigned int)(v12 + 5)], v52, v51) )
                  v53 = 81;
                else
                  v53 = 82;
              }
              else
              {
                v53 = 82;
              }
              if ( v49 )
              {
                __src = v53;
                v23 = sub_1004059DC((int)a1, &__src, 1u);
                if ( (_DWORD)v23 )
                  return v23;
              }
              goto LABEL_140;
          }
          return 1;
        }
        if ( v11 == 81 )
        {
          v36 = (char *)a1[12];
          if ( !v36 )
            return 1;
          a1[12] = *((_QWORD *)v36 + 2);
          if ( *(_QWORD *)v36 )
          {
            if ( v9 == 1 )
              v37 = 0;
            else
              v37 = v10 + 1;
            (*(void (__fastcall **)(_QWORD, __int64, unsigned __int8 *, unsigned __int64, _QWORD))v36)(
              *a1,
              1,
              v37,
              v9 - 1,
              *((_QWORD *)v36 + 1));
          }
          goto LABEL_140;
        }
        if ( v11 == 82 )
        {
          v47 = (char *)a1[12];
          if ( v47 )
          {
            a1[12] = *((_QWORD *)v47 + 2);
            if ( *(_QWORD *)v47 )
              (*(void (__fastcall **)(_QWORD, _QWORD, _QWORD, _QWORD, _QWORD))v47)(*a1, 0, 0, 0, *((_QWORD *)v47 + 1));
            v48 = v47;
            goto LABEL_141;
          }
          return 1;
        }
        if ( v11 != 90 )
          return 1;
        if ( v84 <= 0x10 || (v21 = bswap32(*(_DWORD *)(v85 + 1)), v22 = (unsigned int)(v21 + 17), v84 < v22) )
        {
          __src = 92;
          LODWORD(v87) = 0;
          *(_DWORD *)((char *)&v87 + 3) = 0;
          HIBYTE(v87) = 1;
          v88 = 0;
          v14 = (int)a1;
          v15 = 17;
LABEL_38:
          v23 = sub_1004059DC(v14, &__src, v15);
          if ( !(_DWORD)v23 )
            return 1;
          return v23;
        }
        v54 = v85 + 5;
        v55 = strndup((const char *)v85 + 5, v21);
        if ( v55 )
        {
          v36 = v55;
          v56 = &v54[v21];
          v57 = v54[v21];
          v58 = v56[1];
          v59 = v56[2];
          v60 = v56[3];
          v61 = &v10[v21];
          v62 = *(_DWORD *)&v10[v21 + 9];
          v63 = *(_DWORD *)(v61 + 13);
          v64 = v61 + 17;
          if ( v9 <= v22 )
            v65 = 0;
          else
            v65 = v64;
          if ( v9 <= v22 )
            v66 = 0;
          else
            v66 = v9 - v21 - 17;
          v83 = 0;
          if ( a1[24850] >= a1[24854] )
          {
            v75 = 4;
          }
          else
          {
            v67 = (unsigned int (__fastcall *)(_QWORD, char *, _QWORD, unsigned __int8 *, __int64, __int64 *))a1[9];
            if ( v67 )
            {
              v68 = v63;
              v82 = v58;
              v69 = (v57 << 24) | (v58 << 16) | (v59 << 8) | v60;
              if ( v67(*a1, v55, v69, v65, v66, &v83) )
              {
                v70 = (unsigned int *)calloc(1u, 0x40u);
                if ( v70 )
                {
                  v71 = v70;
                  v72 = *((unsigned int *)a1 + 49706);
                  *((_DWORD *)a1 + 49706) = v72 + 1;
                  *v70 = v72;
                  v70[1] = v69;
                  v73 = *((_DWORD *)a1 + 49710);
                  v70[2] = v73;
                  v70[3] = v73;
                  v74 = *((_DWORD *)a1 + 49711);
                  v70[5] = bswap32(v62);
                  v70[6] = v74;
                  v70[7] = bswap32(v68);
                  *((_QWORD *)v70 + 5) = v83;
                  if ( !(unsigned int)sub_10040444C(a1 + 24847, v72, v70) )
                  {
                    __src = 91;
                    LOBYTE(v87) = v57;
                    BYTE1(v87) = v82;
                    BYTE2(v87) = v59;
                    BYTE3(v87) = v60;
                    v80 = bswap32(v71[2]);
                    HIDWORD(v87) = bswap32(*v71);
                    LODWORD(v88) = v80;
                    HIDWORD(v88) = bswap32(v71[6]);
                    v77 = sub_1004059DC((int)a1, &__src, 0x11u);
                    if ( (_DWORD)v77 )
                      goto LABEL_131;
                    v81 = (void (__fastcall *)(_QWORD, _QWORD, __int64, _QWORD))a1[5];
                    if ( v81 )
                      v81(*a1, *v71, 1, *((_QWORD *)v71 + 5));
                    goto LABEL_140;
                  }
                  free(v71);
                }
                v75 = 4;
              }
              else
              {
                v75 = 1;
              }
              LOBYTE(v58) = v82;
            }
            else
            {
              v75 = 1;
            }
          }
          __src = 92;
          LOBYTE(v87) = v57;
          BYTE1(v87) = v58;
          BYTE2(v87) = v59;
          BYTE3(v87) = v60;
          WORD2(v87) = 0;
          BYTE6(v87) = 0;
          HIBYTE(v87) = v75;
          v88 = 0;
          v77 = sub_1004059DC((int)a1, &__src, 0x11u);
          if ( (_DWORD)v77 )
          {
LABEL_131:
            v6 = v77;
            free(v36);
            return v6;
          }
LABEL_140:
          v48 = v36;
LABEL_141:
          free(v48);
          return 1;
        }
        return 4294967293LL;
      }
      if ( *v85 > 0x5Du )
      {
        if ( v11 != 94 )
        {
          if ( v11 == 96 )
          {
            if ( v84 < 5 )
              return 1;
            v24 = (unsigned int *)sub_100404A0C(a1, bswap32(*(_DWORD *)(v85 + 1)));
            if ( !v24 )
              return 1;
            v24[8] |= 4u;
            v25 = (void (__fastcall *)(_QWORD, _QWORD, _QWORD))a1[7];
            if ( !v25 )
              return 1;
          }
          else
          {
            if ( v11 != 97 )
              return 1;
            if ( v84 < 5 )
              return 1;
            v24 = (unsigned int *)sub_100404A0C(a1, bswap32(*(_DWORD *)(v85 + 1)));
            if ( !v24 )
              return 1;
            v24[8] |= 8u;
            v25 = (void (__fastcall *)(_QWORD, _QWORD, _QWORD))a1[8];
            if ( !v25 )
              return 1;
          }
          v25(*a1, *v24, *((_QWORD *)v24 + 5));
          return 1;
        }
        if ( v84 < 9 )
          return 1;
        v38 = bswap32(*(_DWORD *)(v85 + 5));
        if ( v84 < (unsigned int)(v38 + 9) )
          return 1;
        v39 = sub_100404A0C(a1, bswap32(*(_DWORD *)(v85 + 1)));
        if ( !v39 )
          return 1;
        v40 = (unsigned int *)v39;
        if ( *(_DWORD *)(v39 + 24) >= (unsigned int)v38 )
        {
          v41 = *(_DWORD *)(v39 + 8);
          if ( v41 >= (unsigned int)v38 )
          {
            if ( a1[6] )
            {
              *(_DWORD *)(v39 + 8) = v41 - v38;
              sub_100407380(a1, v39);
              ((void (__fastcall *)(_QWORD, _QWORD, unsigned __int8 *, size_t, _QWORD))a1[6])(
                *a1,
                *v40,
                v10 + 9,
                v38,
                *((_QWORD *)v40 + 5));
              v23 = sub_100404F18(a1, v40, v38);
              if ( !(_DWORD)v23 )
                return 1;
              return v23;
            }
            if ( (_DWORD)v38 )
            {
              v78 = (char *)realloc(*(void **)(v39 + 48), *(_QWORD *)(v39 + 56) + (unsigned int)v38);
              if ( !v78 )
                return 4294967293LL;
              *((_QWORD *)v40 + 6) = v78;
              v79 = *((_QWORD *)v40 + 7);
              memcpy(&v78[v79], v10 + 9, v38);
              *((_QWORD *)v40 + 7) = v79 + v38;
              v41 = v40[2];
            }
            v40[2] = v41 - v38;
            sub_100407380(a1, v40);
            return 1;
          }
        }
        v20 = 44;
      }
      else
      {
        if ( v11 == 91 )
        {
          if ( v84 >= 0x11 )
          {
            v30 = *(_DWORD *)(v85 + 5);
            v31 = *(_DWORD *)(v85 + 9);
            v32 = *(_DWORD *)(v85 + 13);
            v33 = (unsigned int *)sub_100404A0C(a1, bswap32(*(_DWORD *)(v85 + 1)));
            if ( v33 )
            {
              v34 = v33[8];
              if ( (v34 & 0x10) != 0 )
              {
                v33[1] = bswap32(v30);
                v33[5] = bswap32(v31);
                v33[7] = bswap32(v32);
                v33[8] = v34 & 0xFFFFFFEF;
                v35 = (void (__fastcall *)(_QWORD, _QWORD, __int64, _QWORD))a1[5];
                if ( v35 )
                  v35(*a1, *v33, 1, *((_QWORD *)v33 + 5));
              }
            }
          }
          return 1;
        }
        if ( v11 == 92 )
        {
          if ( v84 < 9 )
            return 1;
          v42 = bswap32(*(_DWORD *)(v85 + 1));
          v43 = sub_100404A0C(a1, v42);
          if ( !v43 )
            return 1;
          v36 = (char *)v43;
          v44 = *(_DWORD *)(v43 + 32);
          if ( (v44 & 0x10) == 0 )
            return 1;
          v45 = (void (__fastcall *)(_QWORD, __int64, _QWORD, _QWORD))a1[5];
          if ( v45 )
          {
            v45(*a1, 0xFFFFFFFFLL, 0, *(_QWORD *)(v43 + 40));
            v44 = *((_DWORD *)v36 + 8);
          }
          if ( (v44 & 1) != 0 )
          {
            *((_DWORD *)v36 + 8) = v44 & 0xFFFFFFFE;
            v46 = a1[24852];
            if ( v46 )
              a1[24852] = v46 - 1;
          }
          sub_100404594(a1 + 24847, v42);
          goto LABEL_140;
        }
        if ( v11 != 93 )
          return 1;
        if ( v84 < 9 )
          return 1;
        v16 = *(_DWORD *)(v85 + 5);
        v17 = sub_100404A0C(a1, bswap32(*(_DWORD *)(v85 + 1)));
        if ( !v17 )
          return 1;
        v18 = bswap32(v16);
        v19 = *(_DWORD *)(v17 + 20);
        if ( !__CFADD__(v19, v18) )
        {
          *(_DWORD *)(v17 + 20) = v19 + v18;
          return 1;
        }
        v20 = 45;
      }
      *((_DWORD *)a1 + 48) = v20;
    }
    return 4294967291LL;
  }
  return ssh_session_handshake((__int64)a1);
}