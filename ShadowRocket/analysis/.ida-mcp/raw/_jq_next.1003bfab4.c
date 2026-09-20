// _jq_next @ 0x1003bfab4
__int64 __fastcall jq_next(__int64 a1)
{
  __int64 v2; // x0
  unsigned __int16 *v3; // x23
  _BOOL4 v4; // w26
  __int64 kind; // x0
  __int64 v6; // x20
  unsigned int v8; // w25
  _QWORD **v9; // x0
  char *v10; // x0
  int v11; // w21
  int v12; // w20
  int i; // w22
  __int64 v14; // x0
  _BOOL4 v15; // w28
  __int64 v16; // x0
  __int64 v17; // x24
  __int64 v18; // x20
  __int64 v19; // x1
  __int64 v20; // x21
  __int64 v21; // x22
  unsigned __int16 *v22; // x24
  int v23; // w27
  __int64 v24; // x23
  __int64 v25; // x1
  __int64 v26; // x26
  unsigned __int16 *v27; // x25
  __int64 v28; // x23
  __int64 v29; // x1
  __int64 v30; // x22
  __int64 v31; // x21
  __int64 v32; // x1
  __int64 v33; // x20
  __int64 v34; // x0
  __int64 v35; // x1
  __int64 v36; // x0
  __int64 v37; // x1
  __int64 v38; // x23
  __int64 v39; // x1
  __int64 v40; // x22
  __int64 v41; // x0
  __int64 v42; // x1
  __int64 v43; // x0
  __int64 v44; // x1
  __int64 v45; // x2
  __int64 v46; // x1
  __int64 v47; // x21
  __int64 v48; // x1
  __int64 v49; // x20
  __int64 v50; // x0
  __int64 v51; // x1
  __int64 v52; // x0
  __int64 v53; // x1
  __int64 v54; // x0
  __int64 v55; // x1
  __int64 v56; // x20
  __int64 v57; // x27
  __int64 v58; // x1
  __int64 v59; // x26
  int v60; // w21
  __int64 v61; // x0
  int v62; // w0
  int v63; // w25
  double v64; // d8
  __int64 v65; // x0
  __int64 v66; // x1
  __int64 v67; // x0
  __int64 v68; // x20
  __int64 v69; // x1
  __int64 v70; // x22
  __int64 v71; // x3
  __int64 v72; // x1
  __int64 v73; // x4
  __int64 v74; // x0
  __int64 v75; // x1
  __int64 v76; // x2
  __int64 *v77; // x22
  __int64 v78; // x21
  __int64 v79; // x1
  __int64 v80; // x20
  double v81; // d8
  __int64 v82; // x25
  __int64 v83; // x26
  double v84; // d0
  __int64 v85; // x1
  unsigned __int64 v86; // x22
  int v87; // w0
  int v88; // w8
  __int64 v89; // x0
  __int64 v90; // x0
  __int64 msg; // x21
  __int64 v92; // x1
  __int64 v93; // x20
  unsigned __int16 *v94; // x20
  __int64 v95; // x0
  __int64 v96; // x1
  __int64 v97; // x0
  __int64 v98; // x1
  __int64 v99; // x0
  __int64 v100; // x1
  __int64 v101; // x22
  __int64 v102; // x1
  __int64 v103; // x21
  __int64 v104; // x8
  __int64 v105; // x0
  __int64 v106; // x0
  __int64 v107; // x0
  __int64 v108; // x0
  __int64 v109; // x1
  __int64 v110; // x20
  __int64 v111; // x1
  __int64 v112; // x21
  __int64 *v113; // x22
  __int64 v114; // x1
  int v115; // w24
  __int64 *v116; // x20
  __int64 v117; // x21
  __int64 v118; // x1
  __int64 v119; // x22
  __int64 v120; // x0
  int v121; // w0
  __int64 v122; // x0
  __int64 v123; // x0
  __int64 v124; // x20
  __int64 v125; // x1
  __int64 v126; // x21
  int v127; // w24
  __int64 *v128; // x22
  __int64 v129; // x0
  int refcnt; // w0
  __int64 v131; // x0
  __int64 v132; // x0
  __int64 v133; // x20
  __int64 v134; // x1
  __int64 v135; // x21
  int v136; // w21
  _QWORD *v137; // x20
  __int64 v138; // x0
  __int64 v139; // x0
  __int64 v140; // x1
  __int64 v141; // x0
  __int64 v142; // x1
  __int64 v143; // x0
  __int64 v144; // x1
  __int64 v145; // x0
  __int64 v146; // x0
  __int64 v147; // x1
  __int64 v148; // x0
  __int64 v149; // x1
  __int64 v150; // x0
  __int64 v151; // x1
  __int64 v152; // x0
  __int64 v153; // x1
  __int64 v154; // x1
  __int64 v155; // x22
  __int64 v156; // x1
  __int64 v157; // x23
  __int64 v158; // x0
  __int64 v159; // x1
  __int64 v160; // x20
  __int64 v161; // x21
  __int64 *v162; // x22
  __int64 v163; // x0
  __int64 v164; // x0
  __int64 v165; // x1
  __int64 *v166; // x20
  __int64 v167; // x1
  __int64 v168; // x1
  int v169; // w22
  __int64 v170; // x0
  __int64 v171; // x20
  __int64 v172; // x1
  __int64 v173; // x21
  __int64 v174; // x22
  __int64 v175; // x1
  __int64 v176; // x23
  unsigned int v177; // w8
  __int64 v178; // x0
  __int64 v179; // x1
  __int64 v180; // x2
  __int64 v181; // x3
  __int64 v182; // x20
  __int64 v183; // x21
  unsigned int v184; // w22
  __int64 *j; // x24
  __int64 v186; // x1
  __int64 v187; // x8
  int v188; // w9
  __int64 v189; // x0
  __int64 v190; // x1
  _QWORD *v191; // x20
  __int64 v192; // x0
  __int64 v193; // x1
  __int64 v194; // x1
  __int64 v195; // x25
  __int64 v196; // x1
  __int64 v197; // x23
  __int64 v198; // x27
  __int64 v199; // x1
  __int64 v200; // x26
  __int64 v201; // x21
  __int64 v202; // x1
  __int64 v203; // x28
  __int64 v204; // x0
  __int64 v205; // x1
  int v206; // w8
  __int64 v207; // x1
  __int64 v208; // x1
  __int64 v209; // x20
  __int64 v210; // x1
  __int64 v211; // x21
  __int64 v212; // x0
  __int64 v213; // x1
  __int64 v214; // x0
  __int64 v215; // x1
  double v216; // d0
  __int64 v217; // x1
  __int64 v218; // x20
  __int64 v219; // x1
  __int64 v220; // x21
  __int64 v221; // x0
  __int64 v222; // x1
  __int64 v223; // x21
  __int64 v224; // x1
  __int64 v225; // x20
  __int64 v226; // x0
  __int64 v227; // x1
  __int64 v228; // x20
  __int64 v229; // x1
  __int64 v230; // x21
  __int64 v231; // x0
  __int64 v232; // x1
  int v233; // w27
  __int64 v234; // x22
  __int64 v235; // x25
  __int64 v236; // x1
  unsigned __int64 v237; // x26
  __int64 v238; // x0
  __int64 v239; // x1
  __int64 v240; // x0
  __int64 v241; // x0
  __int64 v242; // x1
  __int64 v243; // x2
  __int64 v244; // x0
  const char *v245; // x20
  __int64 v246; // x0
  __int64 v247; // x1
  const char *v248; // x0
  __int64 v249; // x0
  __int64 v250; // x20
  __int64 v251; // x1
  __int64 v252; // x21
  __int64 v253; // x0
  __int64 v254; // x22
  __int64 v255; // x1
  __int64 v256; // x23
  __int64 v257; // x0
  const char *v258; // x24
  __int64 v259; // x0
  __int64 v260; // x1
  const char *v261; // x0
  __int64 v262; // x0
  __int64 v263; // x24
  __int64 v264; // x1
  __int64 v265; // x22
  __int64 v266; // x25
  __int64 v267; // x21
  __int64 v268; // x1
  __int64 v269; // x1
  __int64 v270; // x0
  __int64 v271; // x1
  __int64 v272; // x1
  __int64 v273; // x0
  unsigned __int64 v274; // x21
  __int64 v275; // x0
  __int64 v276; // x1
  __int64 v277; // x1
  __int64 v278; // x0
  __int64 v279; // x1
  unsigned __int64 v280; // x22
  __int64 v281; // x0
  __int64 v282; // x1
  __int64 v283; // [xsp+0h] [xbp-E0h]
  __int64 v284; // [xsp+10h] [xbp-D0h]
  __int64 v285; // [xsp+18h] [xbp-C8h]
  __int64 v286; // [xsp+18h] [xbp-C8h]
  __int64 v287; // [xsp+28h] [xbp-B8h] BYREF
  __int64 v288; // [xsp+30h] [xbp-B0h] BYREF
  __int64 v289; // [xsp+38h] [xbp-A8h]
  __int64 v290; // [xsp+40h] [xbp-A0h]
  __int64 v291; // [xsp+48h] [xbp-98h]
  __int64 v292; // [xsp+50h] [xbp-90h]
  __int64 v293; // [xsp+58h] [xbp-88h]
  char v294[15]; // [xsp+69h] [xbp-77h] BYREF

  jv_nomem_handler(*(_QWORD *)a1, *(_QWORD *)(a1 + 8));
  v2 = stack_restore(a1);
  if ( !v2 )
    sub_1005231E8();
  v3 = (unsigned __int16 *)v2;
  v4 = *(_DWORD *)(a1 + 128) == 0;
  *(_DWORD *)(a1 + 128) = 0;
  kind = jv_get_kind(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
  if ( (_DWORD)kind != 1 )
    sub_100523030();
  if ( *(_DWORD *)(a1 + 136) )
  {
LABEL_4:
    if ( *(_DWORD *)(a1 + 124) )
      kind = puts("\t<halted>");
    return jv_invalid(kind);
  }
  while ( 2 )
  {
    v8 = *v3;
    if ( *(_DWORD *)(a1 + 124) )
    {
      v9 = (_QWORD **)sub_1003C0DC0(a1);
      dump_operation(*v9, (__int64)v3);
      putchar(9);
      v10 = opcode_describe(v8);
      if ( v4 )
      {
        printf("\t<backtracking>");
      }
      else
      {
        v11 = *((_DWORD *)v10 + 6);
        if ( v11 == -1 )
          v11 = v3[1];
        v12 = *(_DWORD *)(a1 + 76);
        if ( v11 >= 1 )
        {
          for ( i = 0; i != v11; ++i )
          {
            if ( i )
            {
              printf(" | ");
              v12 = *(_DWORD *)(*(_QWORD *)(a1 + 56) + v12 - 4LL);
            }
            if ( !v12 )
              break;
            v14 = jv_copy(*(_QWORD *)(*(_QWORD *)(a1 + 56) + v12), *(_QWORD *)(*(_QWORD *)(a1 + 56) + v12 + 8LL));
            jv_dump(v14);
          }
        }
        if ( (*(_BYTE *)(a1 + 124) & 2) != 0 )
        {
          while ( 1 )
          {
            v12 = *(_DWORD *)(*(_QWORD *)(a1 + 56) + v12 - 4LL);
            if ( !v12 )
              break;
            printf(" || ");
            v16 = jv_copy(*(_QWORD *)(*(_QWORD *)(a1 + 56) + v12), *(_QWORD *)(*(_QWORD *)(a1 + 56) + v12 + 8LL));
            jv_dump(v16);
          }
        }
      }
      kind = putchar(10);
    }
    if ( v4 )
    {
      LOWORD(v8) = v8 + 43;
      kind = jv_get_kind(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
      v15 = kind != 0;
    }
    else
    {
      v15 = 1;
    }
    v4 = 0;
    v17 = (__int64)(v3 + 1);
    switch ( (__int16)v8 )
    {
      case 0:
        v145 = sub_1003C0DC0(a1);
        v146 = jv_copy(*(_QWORD *)(*(_QWORD *)v145 + 24LL), *(_QWORD *)(*(_QWORD *)v145 + 32LL));
        v6 = jv_array_get(v146);
        v103 = v147;
        if ( !(unsigned int)jv_get_kind(v6, v147) )
          sub_100523198();
        v17 = (__int64)(v3 + 2);
        v148 = stack_pop(a1);
        jv_free(v148, v149);
        goto LABEL_149;
      case 1:
        v143 = stack_pop(a1);
        goto LABEL_88;
      case 2:
        v143 = stack_popn(a1);
LABEL_88:
        v6 = v143;
        v103 = v144;
        v152 = jv_copy(v143, v144);
        stack_push(a1, v152, v153);
        goto LABEL_149;
      case 3:
        v133 = stack_pop(a1);
        v135 = v154;
        v155 = stack_pop(a1);
        v157 = v156;
        v158 = jv_copy(v155, v156);
        stack_push(a1, v158, v159);
        goto LABEL_111;
      case 4:
        v131 = sub_1003C0DC0(a1);
        v132 = jv_copy(*(_QWORD *)(*(_QWORD *)v131 + 24LL), *(_QWORD *)(*(_QWORD *)v131 + 32LL));
        v133 = jv_array_get(v132);
        v135 = v134;
        if ( !(unsigned int)jv_get_kind(v133, v134) )
          sub_100523148();
        v17 = (__int64)(v3 + 2);
        goto LABEL_110;
      case 5:
        v150 = stack_pop(a1);
        kind = jv_free(v150, v151);
        goto LABEL_151;
      case 6:
        v136 = v3[2];
        v137 = (_QWORD *)sub_1003C0E18(a1, v3[2], v3[1]);
        if ( *(_DWORD *)(a1 + 124) )
        {
          printf("V%d = ", v136);
          v138 = jv_copy(*v137, v137[1]);
          jv_dump(v138);
          putchar(10);
        }
        v17 = (__int64)(v3 + 3);
        v139 = stack_pop(a1);
        jv_free(v139, v140);
        v141 = jv_copy(*v137, v137[1]);
        goto LABEL_97;
      case 7:
        v160 = v3[1];
        v161 = v3[2];
        v162 = (__int64 *)sub_1003C0E18(a1, v161, v160);
        if ( *(_DWORD *)(a1 + 124) )
        {
          printf("V%d = ", v161);
          v163 = jv_copy(*v162, v162[1]);
          jv_dump(v163);
          putchar(10);
        }
        v17 = (__int64)(v3 + 3);
        v164 = stack_popn(a1);
        jv_free(v164, v165);
        stack_push(a1, *v162, v162[1]);
        v166 = (__int64 *)sub_1003C0E18(a1, v161, v160);
        kind = jv_null(v166);
        v4 = 0;
        *v166 = kind;
        v166[1] = v167;
        goto LABEL_152;
      case 8:
        goto LABEL_70;
      case 9:
        v122 = sub_1003C0DC0(a1);
        v123 = jv_copy(*(_QWORD *)(*(_QWORD *)v122 + 24LL), *(_QWORD *)(*(_QWORD *)v122 + 32LL));
        v124 = jv_array_get(v123);
        v126 = v125;
        if ( !(unsigned int)jv_get_kind(v124, v125) )
          sub_1005230D0();
        v127 = v3[3];
        v128 = (__int64 *)sub_1003C0E18(a1, v3[3], v3[2]);
        if ( *(_DWORD *)(a1 + 124) )
        {
          printf("V%d = ", v127);
          v129 = jv_copy(v124, v126);
          jv_dump(v129);
          refcnt = jv_get_refcnt(v124, v126);
          printf(" (%d)\n", refcnt);
        }
        v17 = (__int64)(v3 + 4);
        kind = jv_free(*v128, v128[1]);
        v4 = 0;
        *v128 = v124;
        v128[1] = v126;
        goto LABEL_152;
      case 10:
      case 11:
        v28 = stack_pop(a1);
        v30 = v29;
        v31 = stack_pop(a1);
        v33 = v32;
        v34 = jv_copy(v28, v30);
        if ( !(unsigned int)sub_1003C0E78(a1, v34, v35) )
        {
          jv_dump_string_trunc(v31, v33, v294, 15);
          jv_dump_string_trunc(v28, v30, &v287, 30);
          v107 = jv_string_fmt("Invalid path expression near attempt to access element %s of %s");
          goto LABEL_141;
        }
        v36 = jv_copy(v31, v33);
        v38 = jv_get(v28, v30, v36, v37);
        v40 = v39;
        if ( (unsigned int)jv_get_kind(v38, v39) )
        {
          v41 = jv_copy(v38, v40);
          sub_1003C0EF8(a1, v31, v33, v41, v42);
          v43 = a1;
          v44 = v38;
          v45 = v40;
          goto LABEL_150;
        }
        jv_free(v31, v33);
        if ( (unsigned __int16)v8 == 10 )
        {
          jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
          *(_QWORD *)(a1 + 40) = v38;
          *(_QWORD *)(a1 + 48) = v40;
          goto LABEL_143;
        }
        v108 = v38;
        v109 = v40;
        goto LABEL_138;
      case 12:
      case 13:
        v47 = stack_pop(a1);
        v49 = v48;
        v50 = jv_copy(v47, v48);
        if ( !(unsigned int)sub_1003C0E78(a1, v50, v51) )
        {
          jv_dump_string_trunc(v47, v49, &v287, 30);
          v107 = jv_string_fmt("Invalid path expression near attempt to iterate through %s");
          goto LABEL_141;
        }
        stack_push(a1, v47, v49);
        v52 = jv_number(-1.0);
        stack_push(a1, v52, v53);
LABEL_36:
        v54 = stack_pop(a1);
        v56 = (unsigned int)(int)jv_number_value(v54, v55);
        v57 = stack_pop(a1);
        v59 = v58;
        if ( (unsigned int)jv_get_kind(v57, v58) == 6 )
        {
          if ( (v8 & 0xFFFE) == 0xC )
            v60 = 0;
          else
            v60 = v56 + 1;
          v61 = jv_copy(v57, v59);
          v62 = jv_array_length(v61);
          if ( v60 < v62 )
          {
            v63 = v62;
            v64 = (double)v60;
            v65 = jv_number((double)v60);
            v284 = v66;
            v285 = v65;
            v67 = jv_copy(v57, v59);
            v68 = jv_array_get(v67);
            v70 = v69;
            if ( v15 )
            {
              if ( v60 == v63 - 1 )
              {
                jv_free(v57, v59);
                v71 = jv_copy(v68, v70);
                v73 = v72;
                v74 = a1;
                v76 = v284;
                v75 = v285;
LABEL_159:
                sub_1003C0EF8(v74, v75, v76, v71, v73);
LABEL_160:
                v241 = a1;
                v242 = v68;
                v243 = v70;
LABEL_161:
                kind = stack_push(v241, v242, v243);
                v4 = 0;
                goto LABEL_152;
              }
              v266 = v284;
LABEL_158:
              v274 = *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32);
              stack_push(a1, v57, v59);
              v275 = jv_number(v64);
              stack_push(a1, v275, v276);
              stack_save((int32x2_t *)a1, (__int64)v3, v274);
              v71 = jv_copy(v68, v70);
              v73 = v277;
              v74 = a1;
              v75 = v285;
              v76 = v266;
              goto LABEL_159;
            }
            v266 = v284;
LABEL_136:
            jv_free(v285, v266);
            jv_free(v68, v70);
          }
        }
        else
        {
          v87 = jv_get_kind(v57, v59);
          v88 = v8 & 0xFFFE;
          if ( v87 == 7 )
          {
            if ( v88 == 12 )
              v89 = jv_object_iter(v57, v59);
            else
              v89 = jv_object_iter_next(v57, v59, v56);
            v267 = v89;
            if ( (unsigned int)jv_object_iter_valid(v57, v59, v89) )
            {
              v285 = jv_object_iter_key(v57, v59, v267);
              v266 = v268;
              v68 = jv_object_iter_value(v57, v59, v267);
              v70 = v269;
              if ( v15 )
              {
                v64 = (double)(int)v267;
                goto LABEL_158;
              }
              goto LABEL_136;
            }
          }
          else
          {
            if ( v88 != 12 )
              sub_1005230A8();
            if ( (unsigned __int16)v8 == 12 )
            {
              v244 = jv_get_kind(v57, v59);
              v245 = (const char *)jv_kind_name(v244);
              v246 = jv_copy(v57, v59);
              v248 = (const char *)jv_dump_string_trunc(v246, v247, &v287, 15);
              v249 = jv_string_fmt("Cannot iterate over %s (%s)", v245, v248);
              v250 = jv_invalid_with_msg(v249);
              v252 = v251;
              jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
              *(_QWORD *)(a1 + 40) = v250;
              *(_QWORD *)(a1 + 48) = v252;
            }
          }
        }
        v108 = v57;
        v109 = v59;
LABEL_138:
        jv_free(v108, v109);
        goto LABEL_143;
      case 14:
      case 15:
      case 40:
        kind = stack_save(
                 (int32x2_t *)a1,
                 (__int64)v3,
                 *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32));
        v4 = 0;
        v17 = (__int64)(v3 + 2);
        goto LABEL_152;
      case 16:
        kind = stack_save(
                 (int32x2_t *)a1,
                 (__int64)v3,
                 *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32));
        goto LABEL_151;
      case 17:
        goto LABEL_53;
      case 18:
        v101 = v3[1];
        v6 = stack_pop(a1);
        v103 = v102;
        if ( (unsigned int)jv_get_kind(v6, v102) - 1 >= 2 )
          v104 = 0;
        else
          v104 = v101;
        v17 = (__int64)&v3[v104 + 2];
        goto LABEL_149;
      case 19:
      case 72:
        goto LABEL_143;
      case 20:
        v110 = stack_pop(a1);
        v112 = v111;
        v113 = (__int64 *)sub_1003C0E18(a1, v3[2], v3[1]);
        if ( (unsigned int)jv_get_kind(*v113, v113[1]) != 6 )
          sub_100523120();
        v17 = (__int64)(v3 + 3);
        kind = jv_array_append(*v113, v113[1], v110, v112);
        v4 = 0;
        *v113 = kind;
        v113[1] = v114;
        goto LABEL_152;
      case 21:
        v68 = stack_pop(a1);
        v70 = v194;
        v195 = stack_pop(a1);
        v197 = v196;
        v198 = stack_pop(a1);
        v200 = v199;
        v201 = stack_pop(a1);
        v203 = v202;
        if ( (unsigned int)jv_get_kind(v201, v202) != 7 )
          sub_1005230F8();
        if ( (unsigned int)jv_get_kind(v198, v200) == 5 )
        {
          v204 = jv_object_set(v201, v203, v198, v200, v195, v197);
          stack_push(a1, v204, v205);
          goto LABEL_160;
        }
        v257 = jv_get_kind(v198, v200);
        v258 = (const char *)jv_kind_name(v257);
        v259 = jv_copy(v198, v200);
        v261 = (const char *)jv_dump_string_trunc(v259, v260, &v287, 15);
        v262 = jv_string_fmt("Cannot use %s (%s) as object key", v258, v261);
        v263 = jv_invalid_with_msg(v262);
        v286 = v70;
        v265 = v264;
        jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
        *(_QWORD *)(a1 + 40) = v263;
        *(_QWORD *)(a1 + 48) = v265;
        jv_free(v68, v286);
        jv_free(v195, v197);
        jv_free(v198, v200);
        v108 = v201;
        v109 = v203;
        goto LABEL_138;
      case 22:
      case 65:
        v77 = (__int64 *)sub_1003C0E18(a1, v3[2], v3[1]);
        v78 = stack_pop(a1);
        v80 = v79;
        if ( !v15 )
          goto LABEL_124;
        if ( (unsigned int)jv_get_kind(*v77, v77[1]) == 4 && (unsigned int)jv_get_kind(v78, v80) == 4 )
        {
          v81 = jv_number_value(*v77, v77[1]);
          if ( v81 < jv_number_value(v78, v80) )
          {
            v17 = (__int64)(v3 + 3);
            v82 = *v77;
            v83 = v77[1];
            v84 = jv_number_value(*v77, v83);
            *v77 = jv_number(v84 + 1.0);
            v77[1] = v85;
            v86 = *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32);
            stack_push(a1, v78, v80);
            stack_save((int32x2_t *)a1, (__int64)v3, v86);
            v43 = a1;
            v44 = v82;
            v45 = v83;
LABEL_150:
            kind = stack_push(v43, v44, v45);
LABEL_151:
            v4 = 0;
            goto LABEL_152;
          }
        }
        else
        {
          v253 = jv_string_fmt("Range bounds must be numeric", v283);
          v254 = jv_invalid_with_msg(v253);
          v256 = v255;
          jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
          *(_QWORD *)(a1 + 40) = v254;
          *(_QWORD *)(a1 + 48) = v256;
        }
LABEL_124:
        v108 = v78;
        v109 = v80;
        goto LABEL_138;
      case 23:
        v218 = stack_pop(a1);
        v220 = v219;
        v221 = jv_copy(v218, v219);
        stack_push(a1, v221, v222);
        kind = stack_push(a1, v218, v220);
        v4 = 0;
        ++*(_DWORD *)(a1 + 120);
        goto LABEL_152;
      case 24:
        v206 = *(_DWORD *)(a1 + 120);
        if ( v206 <= 0 )
          sub_100523170(kind);
        *(_DWORD *)(a1 + 120) = v206 - 1;
        v133 = stack_pop(a1);
        v135 = v207;
LABEL_110:
        v155 = stack_pop(a1);
        v157 = v208;
LABEL_111:
        stack_push(a1, v133, v135);
        v43 = a1;
        v44 = v155;
        v45 = v157;
        goto LABEL_150;
      case 25:
        v209 = stack_pop(a1);
        v211 = v210;
        stack_push(a1, *(_QWORD *)(a1 + 88), *(_QWORD *)(a1 + 96));
        stack_save(
          (int32x2_t *)a1,
          (__int64)v3,
          *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32));
        v212 = jv_number((double)*(int *)(a1 + 120));
        stack_push(a1, v212, v213);
        stack_push(a1, *(_QWORD *)(a1 + 104), *(_QWORD *)(a1 + 112));
        v214 = jv_copy(v209, v211);
        stack_push(a1, v214, v215);
        kind = jv_array(v216);
        v4 = 0;
        *(_QWORD *)(a1 + 88) = kind;
        *(_QWORD *)(a1 + 96) = v217;
        *(_QWORD *)(a1 + 104) = v209;
        *(_QWORD *)(a1 + 112) = v211;
        *(_DWORD *)(a1 + 120) = 0;
        goto LABEL_152;
      case 26:
        v223 = stack_pop(a1);
        v225 = v224;
        v226 = jv_copy(v223, v224);
        if ( (unsigned int)sub_1003C0E78(a1, v226, v227) )
        {
          jv_free(v223, v225);
          v228 = stack_pop(a1);
          v230 = v229;
          v231 = stack_pop(a1);
          v233 = (int)jv_number_value(v231, v232);
          v234 = *(_QWORD *)(a1 + 88);
          v235 = *(_QWORD *)(a1 + 96);
          *(_QWORD *)(a1 + 88) = stack_pop(a1);
          *(_QWORD *)(a1 + 96) = v236;
          v237 = *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32);
          v238 = jv_copy(v234, v235);
          stack_push(a1, v238, v239);
          stack_save((int32x2_t *)a1, (__int64)v3, v237);
          stack_push(a1, v234, v235);
          *(_DWORD *)(a1 + 120) = v233;
          kind = jv_free(*(_QWORD *)(a1 + 104), *(_QWORD *)(a1 + 112));
          v4 = 0;
          *(_QWORD *)(a1 + 104) = v228;
          *(_QWORD *)(a1 + 112) = v230;
LABEL_152:
          v3 = (unsigned __int16 *)v17;
          if ( *(_DWORD *)(a1 + 136) )
            goto LABEL_4;
          continue;
        }
        jv_dump_string_trunc(v223, v225, &v287, 30);
        v107 = jv_string_fmt("Invalid path expression with result %s");
LABEL_141:
        v6 = jv_invalid_with_msg(v107);
        v103 = v272;
LABEL_142:
        jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
        *(_QWORD *)(a1 + 40) = v6;
        *(_QWORD *)(a1 + 48) = v103;
LABEL_143:
        kind = stack_restore(a1);
        if ( kind )
        {
          v17 = kind;
          v4 = 1;
          goto LABEL_152;
        }
        kind = jv_get_kind(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
        if ( !(_DWORD)kind )
        {
          v6 = *(_QWORD *)(a1 + 40);
          *(_QWORD *)(a1 + 40) = jv_null(kind);
          *(_QWORD *)(a1 + 48) = v279;
          return v6;
        }
        return jv_invalid(kind);
      case 27:
        v182 = v3[1];
        v183 = **(_QWORD **)(*(_QWORD *)sub_1003C0DC0(a1) + 40LL);
        v184 = v3[2];
        for ( j = &v288; v182; --v182 )
        {
          *(j - 1) = stack_pop(a1);
          *j = v186;
          j += 2;
        }
        v187 = v183 + 24LL * v184;
        v188 = *(_DWORD *)(v187 + 16);
        if ( v188 > 2 )
        {
          if ( v188 == 3 )
          {
            v189 = (*(__int64 (__fastcall **)(__int64, __int64, __int64, __int64, __int64, __int64, __int64))v187)(
                     a1,
                     v287,
                     v288,
                     v289,
                     v290,
                     v291,
                     v292);
          }
          else
          {
            if ( v188 != 4 )
LABEL_177:
              sub_100523080();
            v283 = v293;
            v189 = (*(__int64 (__fastcall **)(__int64, __int64, __int64, __int64, __int64, __int64, __int64))v187)(
                     a1,
                     v287,
                     v288,
                     v289,
                     v290,
                     v291,
                     v292);
          }
        }
        else if ( v188 == 1 )
        {
          v189 = (*(__int64 (__fastcall **)(__int64, __int64, __int64))v187)(a1, v287, v288);
        }
        else
        {
          if ( v188 != 2 )
            goto LABEL_177;
          v189 = (*(__int64 (__fastcall **)(__int64, __int64, __int64, __int64, __int64))v187)(
                   a1,
                   v287,
                   v288,
                   v289,
                   v290);
        }
        v6 = v189;
        v103 = v190;
        if ( (unsigned int)jv_get_kind(v189, v190) )
        {
          v17 = (__int64)(v3 + 3);
LABEL_149:
          v43 = a1;
          v44 = v6;
          v45 = v103;
          goto LABEL_150;
        }
        v273 = jv_copy(v6, v103);
        if ( !(unsigned int)jv_invalid_has_msg(v273) )
          goto LABEL_143;
        goto LABEL_142;
      case 28:
      case 30:
        v18 = stack_pop(a1);
        v20 = v19;
        v21 = v3[1];
        v22 = v3 + 4;
        v23 = *(_DWORD *)(a1 + 76);
        v24 = sub_1003C0FC0(a1, v3 + 2);
        v26 = v25;
        if ( (unsigned __int16)v8 == 30 )
        {
          v27 = *(unsigned __int16 **)(sub_1003C0DC0(a1) + 16);
          v23 = *(_DWORD *)(sub_1003C0DC0(a1) + 12);
          sub_1003BF9C0(a1);
        }
        else
        {
          v27 = &v22[2 * (unsigned int)v21];
        }
        v240 = sub_1003C1048(a1, v24, v26, v22, v21);
        *(_DWORD *)(v240 + 12) = v23;
        *(_QWORD *)(v240 + 16) = v27;
        v17 = **(_QWORD **)v240;
        v241 = a1;
        v242 = v18;
        v243 = v20;
        goto LABEL_161;
      case 29:
        v6 = stack_pop(a1);
        v103 = v168;
        v169 = *(_DWORD *)(a1 + 76);
        if ( v169 != *(_DWORD *)(sub_1003C0DC0(a1) + 12) )
          sub_100523058();
        v170 = sub_1003C0DC0(a1);
        v17 = *(_QWORD *)(v170 + 16);
        if ( !v17 )
        {
          v280 = *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32);
          v281 = jv_null(v170);
          stack_push(a1, v281, v282);
          stack_save((int32x2_t *)a1, (__int64)v3, v280);
          return v6;
        }
        sub_1003BF9C0(a1);
        goto LABEL_149;
      case 35:
        goto LABEL_152;
      case 39:
        v171 = jv_object(kind);
        v173 = v172;
        v174 = jv_string("__jq");
        v176 = v175;
        v177 = *(_DWORD *)(a1 + 132);
        *(_DWORD *)(a1 + 132) = v177 + 1;
        v178 = jv_number((double)v177);
        v141 = jv_object_set(v171, v173, v174, v176, v178, v179);
LABEL_97:
        v180 = v141;
        v181 = v142;
        v43 = a1;
        v44 = v180;
        v45 = v181;
        goto LABEL_150;
      case 41:
        stack_save(
          (int32x2_t *)a1,
          (__int64)v3,
          *(unsigned int *)(a1 + 76) | ((unsigned __int64)*(unsigned int *)(a1 + 72) << 32));
LABEL_70:
        v115 = v3[2];
        v116 = (__int64 *)sub_1003C0E18(a1, v3[2], v3[1]);
        v117 = stack_pop(a1);
        v119 = v118;
        if ( *(_DWORD *)(a1 + 124) )
        {
          printf("V%d = ", v115);
          v120 = jv_copy(v117, v119);
          jv_dump(v120);
          v121 = jv_get_refcnt(v117, v119);
          printf(" (%d)\n", v121);
        }
        v17 = (__int64)(v3 + 3);
        kind = jv_free(*v116, v116[1]);
        v4 = 0;
        *v116 = v117;
        v116[1] = v119;
        goto LABEL_152;
      case 42:
        v105 = sub_1003C0DC0(a1);
        v106 = jv_copy(*(_QWORD *)(*(_QWORD *)v105 + 24LL), *(_QWORD *)(*(_QWORD *)v105 + 32LL));
        v107 = jv_array_get(v106);
        goto LABEL_141;
      case 55:
      case 56:
        goto LABEL_36;
      case 57:
        if ( !v15 )
          goto LABEL_143;
LABEL_53:
        v4 = 0;
        goto LABEL_54;
      case 58:
        if ( v15 )
          goto LABEL_64;
        v90 = jv_copy(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
        msg = jv_invalid_get_msg(v90);
        v93 = v92;
        if ( !(unsigned int)jv_get_kind(msg, v92) )
        {
          v278 = jv_copy(msg, v93);
          if ( (unsigned int)jv_invalid_has_msg(v278) )
          {
            jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
            *(_QWORD *)(a1 + 40) = msg;
            *(_QWORD *)(a1 + 48) = v93;
            goto LABEL_143;
          }
        }
        jv_free(msg, v93);
        v94 = &v3[v3[1]];
        v95 = stack_pop(a1);
        jv_free(v95, v96);
        v97 = jv_invalid_get_msg(*(_QWORD *)(a1 + 40));
        v99 = stack_push(a1, v97, v98);
        kind = jv_null(v99);
        v4 = 0;
        *(_QWORD *)(a1 + 40) = kind;
        *(_QWORD *)(a1 + 48) = v100;
        v17 = (__int64)(v94 + 2);
        goto LABEL_152;
      case 59:
        if ( v15 )
          goto LABEL_143;
        v107 = jv_copy(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
        goto LABEL_141;
      case 68:
      case 69:
        jv_free(*(_QWORD *)(a1 + 88), *(_QWORD *)(a1 + 96));
        *(_QWORD *)(a1 + 88) = stack_pop(a1);
        *(_QWORD *)(a1 + 96) = v46;
        goto LABEL_143;
      case 83:
        if ( !(unsigned int)jv_get_kind(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48)) )
        {
          v270 = jv_free(*(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
          kind = jv_null(v270);
          v4 = 0;
          *(_QWORD *)(a1 + 40) = kind;
          *(_QWORD *)(a1 + 48) = v271;
LABEL_54:
          v17 = (__int64)&v3[v3[1] + 2];
          goto LABEL_152;
        }
LABEL_64:
        v108 = stack_pop(a1);
        goto LABEL_138;
      case 84:
        v191 = (_QWORD *)sub_1003C0E18(a1, v3[2], v3[1]);
        v192 = jv_free(*v191, v191[1]);
        *v191 = jv_null(v192);
        v191[1] = v193;
        goto LABEL_143;
      default:
        sub_1005231C0();
    }
  }
}
