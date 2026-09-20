// _ngtcp2_conn_write_vmsg @ 0x1004780e0
__int64 __fastcall ngtcp2_conn_write_vmsg(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        _BYTE *a4,
        unsigned __int8 *a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        unsigned __int64 a9)
{
  int v16; // w24
  __int64 v17; // x0
  unsigned __int64 v18; // x11
  int v19; // w8
  bool v20; // cf
  unsigned int v21; // w8
  unsigned __int64 v22; // x8
  unsigned __int64 v23; // x8
  unsigned __int64 v24; // x20
  unsigned __int64 v25; // x0
  __int64 v26; // x28
  unsigned __int64 v27; // x8
  unsigned __int64 v28; // x8
  unsigned __int64 v30; // x8
  unsigned __int64 v31; // x8
  unsigned __int64 v32; // x20
  unsigned __int64 v33; // x0
  int v34; // w28
  __int64 v35; // x20
  int v36; // w10
  __int64 v37; // x5
  int v38; // w25
  unsigned __int64 v39; // x20
  unsigned __int64 v40; // x0
  unsigned __int8 *v41; // x28
  __int64 v42; // x8
  __int64 v43; // x25
  __int64 v44; // x0
  __int64 v45; // x1
  __int64 v46; // x8
  unsigned __int64 v47; // x3
  __int64 v48; // x0
  __int64 v49; // x20
  __int64 v50; // x20
  __int64 v51; // x4
  unsigned __int8 *v52; // x21
  __int64 v53; // x0
  __int64 v54; // x8
  unsigned __int64 v55; // x20
  __int64 v56; // x0
  __int64 v57; // x1
  __int64 v58; // x8
  __int64 v59; // x20
  __int64 v60; // x0
  int v61; // w0
  int v62; // w0
  int v63; // w0
  int v64; // w0
  int v65; // w0
  int v66; // w0
  _BYTE *v67; // x0
  void (__fastcall *v68)(_QWORD, _QWORD, _BYTE *); // x8
  int v69; // w28
  _BYTE *v70; // x21
  _BYTE *v71; // x1
  unsigned __int64 v72; // x23
  __int64 v73; // x0
  __int64 v74; // x8
  __int64 v75; // x0
  unsigned int v76; // w28
  _BYTE *v77; // x21
  unsigned __int64 v78; // x23
  _BOOL4 v79; // w8
  _QWORD *v80; // x9
  _QWORD *v81; // x8
  __int64 v82; // x28
  _BYTE *v83; // x21
  unsigned __int64 v84; // x23
  __int64 v85; // x24
  unsigned __int64 v86; // x28
  int v87; // w0
  __int64 v88; // x0
  __int64 v89; // x24
  _BYTE *v90; // x21
  unsigned __int64 v91; // x23
  _BYTE *v92; // x21
  unsigned __int64 v93; // x23
  __int64 v94; // x24
  unsigned __int64 v95; // x28
  int v96; // w0
  _BYTE *v97; // x27
  unsigned __int64 v98; // x23
  unsigned __int64 v99; // x24
  unsigned __int64 v100; // x0
  unsigned __int64 v101; // x23
  unsigned __int8 *v102; // x26
  __int64 v103; // x25
  __int64 v104; // x21
  __int64 v105; // x0
  int v106; // w0
  int v107; // w0
  int v108; // w0
  int v109; // w0
  int v110; // w0
  int v111; // w0
  _BYTE *v112; // x0
  void (__fastcall *v113)(_QWORD, _QWORD, _BYTE *); // x8
  __int64 v114; // x24
  __int64 v115; // x5
  unsigned __int64 v116; // x20
  unsigned __int64 v117; // x26
  __int64 v118; // x8
  unsigned __int64 v119; // x10
  unsigned __int64 v120; // x3
  __int64 v121; // x8
  unsigned __int64 v122; // x20
  __int64 v123; // x0
  unsigned __int64 v124; // x26
  __int64 v125; // x20
  __int64 v126; // x0
  int v127; // w0
  int v128; // w0
  int v129; // w0
  int v130; // w0
  int v131; // w0
  int v132; // w0
  __int64 v133; // x0
  _BYTE *v134; // x0
  void (__fastcall *v135)(_QWORD, _QWORD, _BYTE *); // x8
  unsigned __int64 v136; // x20
  int v137; // w0
  __int64 v138; // x8
  __int64 v139; // [xsp+8h] [xbp-88h]
  __int64 v140; // [xsp+10h] [xbp-80h]
  unsigned int v141; // [xsp+10h] [xbp-80h]
  __int64 v142; // [xsp+18h] [xbp-78h]
  unsigned __int64 v143; // [xsp+18h] [xbp-78h]
  unsigned int v144; // [xsp+24h] [xbp-6Ch]
  unsigned int v145; // [xsp+24h] [xbp-6Ch]
  unsigned int v146; // [xsp+24h] [xbp-6Ch]
  __int64 v147; // [xsp+28h] [xbp-68h]
  unsigned __int8 *v148; // [xsp+30h] [xbp-60h]
  unsigned __int8 *v149; // [xsp+30h] [xbp-60h]
  unsigned __int64 v150; // [xsp+30h] [xbp-60h]
  unsigned __int64 v151; // [xsp+30h] [xbp-60h]
  __int64 v152; // [xsp+38h] [xbp-58h]

  v16 = *(_DWORD *)(a1 + 9984);
  sub_100475A34(a1);
  if ( a2 )
    ngtcp2_path_copy(a2);
  v17 = sub_100478E9C(a1, a1 + 2296, a6);
  v18 = v17;
  if ( (v16 & 0x1000) == 0 )
  {
    if ( a4 )
      *a4 = 0;
    *(_OWORD *)(a1 + 9952) = 0u;
  }
  v19 = *(_DWORD *)(a1 + 192);
  if ( v19 > 3 )
  {
    if ( v19 != 4 )
    {
      if ( v19 == 5 )
        return -223;
      if ( v19 == 6 )
        return -224;
      return 0;
    }
    v30 = *(_QWORD *)(a1 + 6016);
    if ( v30 == -1 )
    {
      v147 = a1 + 0x2000;
      v152 = a8;
      v49 = 0;
      goto LABEL_109;
    }
    v20 = a9 >= v30;
    v31 = a9 - v30;
    if ( v20 )
    {
      v147 = a1 + 0x2000;
      v152 = a8;
      v49 = 0;
      *(_QWORD *)(a1 + 6024) += v31;
      *(_QWORD *)(a1 + 6016) = -1;
      goto LABEL_109;
    }
    if ( (v16 & 0x1000) != 0 )
      sub_100528BB8();
    if ( *(_DWORD *)(a1 + 9992) && (*(_BYTE *)(a1 + 2472) & 1) == 0 )
    {
      v32 = v17;
      v33 = sub_100478FE8(a1, a1 + 2296);
      if ( !v33 )
        return 0;
      if ( v32 >= v33 )
        v18 = v33;
      else
        v18 = v32;
    }
    return sub_100479530(a1, a4, a5, v18, 64, a9);
  }
  v20 = (unsigned int)v19 >= 2;
  v21 = v19 - 2;
  if ( !v20 )
  {
    v27 = *(_QWORD *)(a1 + 6016);
    if ( v27 != -1 )
    {
      v20 = a9 >= v27;
      v28 = a9 - v27;
      if ( !v20 )
      {
        if ( (v16 & 0x1000) != 0 )
          sub_100528C08();
        return sub_100478EF8(a1, a4, a5, v18, a9);
      }
      *(_QWORD *)(a1 + 6024) += v28;
      *(_QWORD *)(a1 + 6016) = -1;
    }
    v147 = a1 + 0x2000;
    if ( *(_DWORD *)(a1 + 9992) )
      sub_100528C30();
    v34 = *(_DWORD *)(a1 + 9984);
    v144 = a7;
    v148 = a5;
    v152 = a8;
    if ( a8 )
    {
      if ( *(_DWORD *)a8 == 1 )
      {
        v142 = v17;
        v50 = ngtcp2_vec_len(*(_QWORD *)(a8 + 8), *(_QWORD *)(a8 + 16));
        if ( !sub_10048532C(a1) )
        {
          v38 = 0;
          v37 = v50 + 9;
          v36 = 1;
LABEL_84:
          v18 = v142;
          v51 = (2 * (*(_BYTE *)(v152 + 40) & 1)) | (unsigned int)a7;
          v48 = v152;
LABEL_85:
          v141 = v51;
          v139 = v48;
          if ( (v34 & 0x1000) == 0 )
          {
            v69 = v36;
            v70 = a4;
            v71 = a4;
            v72 = v18;
            v49 = sub_100479030(a1, v71, v148, v18, v51, v37, a9);
            if ( v49 < 0 )
              return v49;
            if ( (*(_BYTE *)(a1 + 9984) & 0x20) != 0 )
            {
              v74 = v144;
              a5 = v148;
              v18 = v72;
            }
            else
            {
              v18 = v72;
              if ( (v38 | v69) == 1 )
              {
                a5 = v148;
                if ( *(_QWORD *)(a1 + 6576) )
                {
                  if ( v49 )
                    v141 |= (unsigned int)((__int64 (*)(void))ngtcp2_pkt_get_type_long)() == 16;
                  goto LABEL_96;
                }
                v74 = v144;
              }
              else
              {
                v74 = v144;
                a5 = v148;
              }
            }
            a4 = v70;
            a7 = v74;
            goto LABEL_104;
          }
          if ( *(_QWORD *)(a1 + 976) )
            sub_100528C58();
          a5 = v148;
          if ( *(_QWORD *)(a1 + 952) )
            sub_100528C80();
          if ( !*(_QWORD *)(a1 + 6576) )
            sub_100528CA8();
          v70 = a4;
          v72 = v18;
          v49 = *(_QWORD *)(a1 + 8048);
LABEL_96:
          if ( !(unsigned int)sub_10047B4E0(a1) )
          {
            v73 = sub_1004796A8(a1, v70, &a5[v49], v72 - v49, v49, v139, 17, v141, a9);
            v26 = v73;
            if ( v73 < 0 )
            {
              if ( v73 == -230 )
                goto LABEL_151;
              if ( v73 != -208 )
                return v26;
              if ( (v141 & 2) != 0 )
              {
LABEL_151:
                *(_QWORD *)(a1 + 8048) = v49;
                return v26;
              }
              v18 = v72;
              a4 = v70;
              if ( !v49 )
                return -208;
              goto LABEL_100;
            }
            v49 += v73;
          }
          v18 = v72;
          a4 = v70;
LABEL_100:
          v26 = v49;
          a7 = v144;
          if ( v49 < 0 )
            return v26;
LABEL_104:
          if ( *(_DWORD *)(a1 + 192) == 4 )
          {
            if ( v49 )
            {
              if ( ((char)*a5 & 0x80000000) == 0 )
                sub_100528CF8();
              v75 = *(unsigned int *)(a1 + 9980);
              if ( !(_DWORD)v75 )
                sub_100528CD0();
              v76 = a7;
              v77 = a4;
              v78 = v18;
              v79 = ngtcp2_pkt_get_type_long(v75, *a5) == 16;
              a5 += v49;
              v18 = v78;
              v47 = v78 - v49;
              a4 = v77;
              a7 = v79 | v76;
LABEL_119:
              if ( !*(_QWORD *)(a1 + 952) )
                sub_100528D48();
              v80 = *(_QWORD **)(a1 + 704);
              v81 = *(_QWORD **)(a1 + 712);
              if ( v80 && *v80 == 0x3FFFFFFFFFFFFFFFLL
                || v81 && *v81 == 0x3FFFFFFFFFFFFFFFLL
                || *(_QWORD *)(a1 + 720) == 0x3FFFFFFFFFFFFFFFLL )
              {
                return -214;
              }
              if ( v152 )
              {
                v82 = v147;
                if ( *(_DWORD *)v152 <= 1u )
                  a7 = (2 * (*(_BYTE *)(v152 + 40) & 1)) | (unsigned int)a7;
              }
              else
              {
                v82 = v147;
              }
              if ( (v16 & 0x1000) != 0 )
              {
                v26 = *(_QWORD *)(a1 + 8048);
LABEL_136:
                v88 = sub_1004796A8(a1, a4, a5, v47, v26, v152, 64, a7, a9);
                goto LABEL_137;
              }
              *(_DWORD *)(a1 + 8064) = a7 & 1;
              if ( *(_DWORD *)(a1 + 192) == 4 )
              {
                v145 = a7;
                v83 = a4;
                v84 = v18;
                v85 = v82;
                v86 = v47;
                v87 = sub_100475EB0(a1, a9);
                v47 = v86;
                v82 = v85;
                v18 = v84;
                a4 = v83;
                a7 = v145;
                if ( v87 )
                  return v87;
              }
              if ( *(_QWORD *)(a1 + 2248) )
                goto LABEL_141;
              v146 = a7;
              v92 = a4;
              v93 = v18;
              v94 = v82;
              v95 = v47;
              v96 = sub_10047B4E0(a1);
              v47 = v95;
              v82 = v94;
              v18 = v93;
              a4 = v92;
              a7 = v146;
              if ( !v96 )
              {
LABEL_141:
                if ( !v49 && (*(_BYTE *)(a1 + 9986) & 2) == 0 )
                {
                  v150 = v47;
                  v89 = a7;
                  v90 = a4;
                  v91 = v18;
                  v88 = sub_10047B614(a1, a2, v90, a5, a6, a9);
                  if ( v88 || *(_QWORD *)(a1 + 8456) && (v88 = sub_10047B7E8(a1, a2, v90, a5, a6, a9)) != 0 )
                  {
                    v26 = 0;
                    LOBYTE(a7) = v89;
                    goto LABEL_137;
                  }
                  if ( !*(_QWORD *)(a1 + 8464) )
                    goto LABEL_223;
                  v47 = v150;
                  if ( (*(_BYTE *)(a1 + 2472) & 1) == 0 )
                  {
                    v18 = v91;
                    a4 = v90;
                    a7 = v89;
                    goto LABEL_156;
                  }
                  v138 = *(_QWORD *)(a1 + 712);
                  if ( v138 )
                  {
                    if ( !(unsigned int)ngtcp2_strm_streamfrq_empty(v138 + 272) )
                    {
LABEL_223:
                      v18 = v91;
                      a4 = v90;
                      a7 = v89;
                      v47 = v150;
                      goto LABEL_156;
                    }
                  }
                  v88 = sub_10047BB4C(a1, v90, a5, a6, a9);
                  v18 = v91;
                  a4 = v90;
                  a7 = v89;
                  v47 = v150;
                  if ( v88 )
                  {
                    v26 = 0;
                    goto LABEL_137;
                  }
                }
              }
              else
              {
                v47 = 0;
              }
LABEL_156:
              if ( *(_DWORD *)(a1 + 9992) && (*(_BYTE *)(a1 + 2472) & 1) == 0 )
              {
                v97 = a4;
                v98 = v18;
                v99 = v47;
                v100 = sub_100478FE8(a1, a1 + 2296);
                if ( v98 >= v100 )
                  v18 = v100;
                else
                  v18 = v98;
                if ( v99 >= v100 )
                  v47 = v100;
                else
                  v47 = v99;
                if ( v100 )
                {
                  a4 = v97;
                }
                else
                {
                  a4 = v97;
                  if ( *(_QWORD *)(a1 + 8272) != -1 )
                  {
                    if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(v82 + 296) & 8) != 0 )
                    {
                      v151 = v47;
                      v101 = v18;
                      v102 = a5;
                      v103 = a7;
                      v104 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
                      v105 = ngtcp2_log_timestamp(a1 + 8472);
                      v106 = ngtcp2_fmt_write_uint64w(v104, v105, 8);
                      v107 = ngtcp2_fmt_write_str(v106, " 0x");
                      v108 = ngtcp2_fmt_write_str(v107, (char *)(a1 + 8520));
                      v109 = ngtcp2_fmt_write_str(v108, " ");
                      v110 = ngtcp2_fmt_write_str(v109, "ldc");
                      v111 = ngtcp2_fmt_write_str(v110, " ");
                      v112 = (_BYTE *)ngtcp2_fmt_write_str(
                                        v111,
                                        "loss detection timer canceled due to amplification limit");
                      *v112 = 0;
                      v113 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
                      if ( v113 )
                        v113(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v112[-*(_QWORD *)(a1 + 8568)]);
                      else
                        (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
                          *(_QWORD *)(a1 + 8512),
                          "%s",
                          *(const char **)(a1 + 8568));
                      a7 = v103;
                      a5 = v102;
                      v18 = v101;
                      a4 = v97;
                      v47 = v151;
                    }
                    *(_OWORD *)(v82 + 72) = xmmword_1006699E0;
                  }
                }
              }
              if ( v49 )
              {
                v114 = v82;
                v26 = v49;
                v115 = v152;
              }
              else
              {
                v116 = v47;
                v117 = v18;
                if ( (unsigned int)sub_10047BD48(a1) )
                {
                  v118 = *(_QWORD *)(a1 + 704);
                  v119 = v117;
                  v120 = v116;
                  if ( v118 && *(_QWORD *)(v118 + 1528)
                    || (v121 = *(_QWORD *)(a1 + 712), *(_QWORD *)(v121 + 1528))
                    || !*(_QWORD *)(v121 + 1520)
                    && (v137 = ngtcp2_strm_streamfrq_empty(v121 + 272), v120 = v116, v119 = v117, !v137) )
                  {
                    v120 = v119;
                  }
                  v114 = v82;
                  v122 = v120;
                  v123 = sub_10047BDD0(a1, a4, a5);
                  v26 = v123;
                  if ( v123 < 0 )
                    return v26;
                  if ( !v123 )
                  {
                    v115 = v152;
                    if ( v122 )
                    {
                      v47 = v122;
                      v26 = 0;
                      v18 = v117;
                    }
                    else
                    {
                      v26 = sub_100478EF8(a1, a4, a5, v117, a9);
                      if ( v26 )
                        return v26;
                      v18 = v117;
                      v47 = 0;
                      v115 = v152;
                    }
                    goto LABEL_197;
                  }
                  a7 = (unsigned int)a7
                     | ((unsigned int)ngtcp2_pkt_get_type_long(*(unsigned int *)(a1 + 9980), *a5) == 16);
                  a5 += v26;
                  v116 = v122 - v26;
                  if ( (unsigned int)sub_10047B4E0(a1) )
                  {
                    v47 = v116;
                    if ( !*(_QWORD *)(a1 + 2248) )
                      return v26;
                    goto LABEL_199;
                  }
                }
                else
                {
                  v114 = v82;
                  v26 = 0;
                }
                v115 = v152;
                v18 = v117;
                v47 = v116;
              }
LABEL_197:
              if ( *(_QWORD *)(a1 + 2248) )
              {
                v152 = v115;
LABEL_199:
                if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(v114 + 296) & 1) != 0 )
                {
                  v124 = v47;
                  v125 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
                  v126 = ngtcp2_log_timestamp(a1 + 8472);
                  v127 = ngtcp2_fmt_write_uint64w(v125, v126, 8);
                  v128 = ngtcp2_fmt_write_str(v127, " 0x");
                  v129 = ngtcp2_fmt_write_str(v128, (char *)(a1 + 8520));
                  v130 = ngtcp2_fmt_write_str(v129, " ");
                  v131 = ngtcp2_fmt_write_str(v130, "con");
                  v132 = ngtcp2_fmt_write_str(v131, " ");
                  v133 = ngtcp2_fmt_write_str(v132, "transmit probe pkt left=");
                  v134 = (_BYTE *)ngtcp2_fmt_write_uint64(v133, *(_QWORD *)(a1 + 2248));
                  *v134 = 0;
                  v135 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
                  if ( v135 )
                    v135(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v134[-*(_QWORD *)(a1 + 8568)]);
                  else
                    (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
                      *(_QWORD *)(a1 + 8512),
                      "%s",
                      *(const char **)(a1 + 8568));
                  v47 = v124;
                }
                goto LABEL_136;
              }
              v136 = v18;
              v88 = sub_1004796A8(a1, a4, a5, v47, v26, v115, 64, a7, a9);
              if ( v88 )
              {
                if ( v88 == -202 )
                  sub_100528D20();
              }
              else
              {
                if ( v26 )
                {
                  v88 = 0;
                  goto LABEL_138;
                }
                v88 = sub_100479530(a1, a4, a5, v136, 64, a9);
              }
LABEL_137:
              if ( (v88 & 0x8000000000000000LL) == 0 )
              {
LABEL_138:
                v26 += v88;
                return v26;
              }
              if ( v88 != -230 )
              {
                if ( v88 != -208 )
                  return v88;
                if ( (a7 & 2) == 0 )
                {
                  if ( v26 )
                    return v26;
                  return v88;
                }
              }
              *(_QWORD *)(a1 + 8048) = v26;
              return v88;
            }
LABEL_109:
            v47 = v18;
            goto LABEL_119;
          }
          return v49;
        }
LABEL_63:
        v48 = 0;
        v38 = 0;
        v36 = 0;
        v37 = 0;
        v51 = a7;
        v18 = v142;
        goto LABEL_85;
      }
      if ( !*(_DWORD *)a8 )
      {
        v142 = v17;
        v35 = ngtcp2_vec_len(*(_QWORD *)(a8 + 16), *(_QWORD *)(a8 + 24));
        if ( !sub_10048532C(a1) )
        {
          v36 = 0;
          if ( (unsigned __int64)(v35 + 25) >= 0x80 )
            v37 = 128;
          else
            v37 = v35 + 25;
          v38 = 1;
          goto LABEL_84;
        }
        goto LABEL_63;
      }
      v38 = 0;
      v36 = 0;
      v37 = 0;
      v48 = a8;
    }
    else
    {
      v48 = 0;
      v38 = 0;
      v36 = 0;
      v37 = 0;
    }
    v51 = a7;
    goto LABEL_85;
  }
  if ( v21 >= 2 )
    return 0;
  v22 = *(_QWORD *)(a1 + 6016);
  if ( v22 != -1 )
  {
    v20 = a9 >= v22;
    v23 = a9 - v22;
    if ( !v20 )
    {
      if ( (v16 & 0x1000) != 0 )
        sub_100528BE0();
      if ( (*(_BYTE *)(a1 + 2472) & 1) != 0 )
        return sub_100478EF8(a1, a4, a5, v18, a9);
      v24 = v17;
      v25 = sub_100478FE8(a1, a1 + 2296);
      if ( v25 )
      {
        if ( v24 >= v25 )
          v18 = v25;
        else
          v18 = v24;
        return sub_100478EF8(a1, a4, a5, v18, a9);
      }
      return 0;
    }
    *(_QWORD *)(a1 + 6024) += v23;
    *(_QWORD *)(a1 + 6016) = -1;
  }
  v152 = a8;
  v147 = a1 + 0x2000;
  if ( (v16 & 0x1000) == 0 )
  {
    v39 = v17;
    if ( (*(_BYTE *)(a1 + 2472) & 1) == 0 )
    {
      v39 = v17;
      v40 = sub_100478FE8(a1, a1 + 2296);
      if ( !v40 )
      {
        if ( *(_QWORD *)(a1 + 8272) != -1 )
        {
          if ( (*(_QWORD *)(a1 + 8472) || *(_QWORD *)(a1 + 8480)) && (*(_BYTE *)(a1 + 8488) & 8) != 0 )
          {
            v59 = ngtcp2_fmt_write_str(*(_QWORD *)(a1 + 8568), "I");
            v60 = ngtcp2_log_timestamp(a1 + 8472);
            v61 = ngtcp2_fmt_write_uint64w(v59, v60, 8);
            v62 = ngtcp2_fmt_write_str(v61, " 0x");
            v63 = ngtcp2_fmt_write_str(v62, (char *)(a1 + 8520));
            v64 = ngtcp2_fmt_write_str(v63, " ");
            v65 = ngtcp2_fmt_write_str(v64, "ldc");
            v66 = ngtcp2_fmt_write_str(v65, " ");
            v67 = (_BYTE *)ngtcp2_fmt_write_str(v66, "loss detection timer canceled due to amplification limit");
            *v67 = 0;
            v68 = *(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))(a1 + 8472);
            if ( v68 )
              v68(*(_QWORD *)(a1 + 8512), *(_QWORD *)(a1 + 8568), &v67[-*(_QWORD *)(a1 + 8568)]);
            else
              (*(void (**)(_QWORD, const char *, ...))(a1 + 8480))(
                *(_QWORD *)(a1 + 8512),
                "%s",
                *(const char **)(a1 + 8568));
          }
          v26 = 0;
          *(_OWORD *)(a1 + 8264) = xmmword_1006699E0;
          return v26;
        }
        return 0;
      }
      v18 = v39;
      if ( v39 >= v40 )
        v39 = v40;
    }
    v143 = v18;
    v41 = a5;
    v42 = *(_QWORD *)(a1 + 704);
    if ( v42 )
    {
      v43 = a7;
      v44 = ngtcp2_rtb_head(v42 + 1312);
      if ( v45 != *(_DWORD *)(v44 + 280) || *(_QWORD *)v44 )
      {
        v46 = *(_QWORD *)(*(_QWORD *)(v44 + 8 * v45 + 16) + 8LL);
LABEL_68:
        v140 = v46;
        v52 = v41;
        v53 = sub_100479030(a1, a4, v41, v39, v43, 0, a9);
        v26 = v53;
        if ( v53 < 0 )
          return v26;
        v149 = &v52[v53];
        v47 = v39 - v53;
        if ( v53 && (v54 = *(_QWORD *)(a1 + 704)) != 0 )
        {
          v55 = v39 - v53;
          v56 = ngtcp2_rtb_head(v54 + 1312);
          if ( v57 == *(_DWORD *)(v56 + 280) && !*(_QWORD *)v56 )
          {
            a7 = v43;
            a5 = v149;
            v18 = v143;
            v47 = v55;
          }
          else
          {
            v58 = *(_QWORD *)(v56 + 8 * v57 + 16);
            v18 = v143;
            v47 = v55;
            if ( *(_QWORD *)(v58 + 8) == v140 )
              a7 = v43;
            else
              a7 = (*(unsigned __int8 *)(v58 + 112) >> 2) & 1 | (unsigned int)v43;
            a5 = v149;
          }
        }
        else
        {
          a7 = v43;
          a5 = v149;
          v18 = v143;
        }
        goto LABEL_118;
      }
    }
    else
    {
      v43 = a7;
    }
    v46 = -1;
    goto LABEL_68;
  }
  v26 = 0;
  v47 = v17;
LABEL_118:
  v49 = v26;
  if ( *(_QWORD *)(a1 + 952) )
    goto LABEL_119;
  return v26;
}
