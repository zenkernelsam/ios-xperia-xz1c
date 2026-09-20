// _ngtcp2_log_remote_tp @ 0x10048bee8
__int64 __fastcall ngtcp2_log_remote_tp(__int64 result, __int64 a2)
{
  __int64 v2; // x20
  __int64 v3; // x0
  __int64 v4; // x0
  __int64 v5; // x0
  __int64 v6; // x0
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x0
  _BYTE *v11; // x0
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x0
  __int64 v16; // x0
  __int64 v17; // x0
  __int64 v18; // x0
  _BYTE *v19; // x0
  __int64 v20; // x0
  __int64 v21; // x0
  __int64 v22; // x0
  __int64 v23; // x0
  __int64 v24; // x0
  __int64 v25; // x0
  __int64 v26; // x0
  __int64 v27; // x0
  _BYTE *v28; // x0
  __int64 v29; // x0
  __int64 v30; // x0
  __int64 v31; // x0
  __int64 v32; // x0
  __int64 v33; // x0
  __int64 v34; // x0
  __int64 v35; // x0
  _BYTE *v36; // x0
  __int64 v37; // x0
  __int64 v38; // x0
  __int64 v39; // x0
  __int64 v40; // x0
  __int64 v41; // x0
  __int64 v42; // x0
  __int64 v43; // x0
  __int64 v44; // x0
  _BYTE *v45; // x0
  __int64 v46; // x0
  __int64 v47; // x0
  __int64 v48; // x0
  __int64 v49; // x0
  __int64 v50; // x0
  __int64 v51; // x0
  __int64 v52; // x0
  __int64 v53; // x0
  _BYTE *v54; // x0
  __int64 v55; // x0
  __int64 v56; // x0
  __int64 v57; // x0
  __int64 v58; // x0
  __int64 v59; // x0
  __int64 v60; // x0
  __int64 v61; // x0
  __int64 v62; // x0
  _BYTE *v63; // x0
  __int64 v64; // x0
  __int64 v65; // x0
  __int64 v66; // x0
  __int64 v67; // x0
  __int64 v68; // x0
  __int64 v69; // x0
  __int64 v70; // x0
  __int64 v71; // x0
  _BYTE *v72; // x0
  __int64 v73; // x0
  __int64 v74; // x0
  __int64 v75; // x0
  __int64 v76; // x0
  __int64 v77; // x0
  __int64 v78; // x0
  __int64 v79; // x0
  __int64 v80; // x0
  _BYTE *v81; // x0
  __int64 v82; // x0
  __int64 v83; // x0
  __int64 v84; // x0
  __int64 v85; // x0
  __int64 v86; // x0
  __int64 v87; // x0
  __int64 v88; // x0
  __int64 v89; // x0
  _BYTE *v90; // x0
  __int64 v91; // x0
  __int64 v92; // x0
  __int64 v93; // x0
  __int64 v94; // x0
  __int64 v95; // x0
  __int64 v96; // x0
  __int64 v97; // x0
  __int64 v98; // x0
  _BYTE *v99; // x0
  __int64 v100; // x0
  __int64 v101; // x0
  __int64 v102; // x0
  __int64 v103; // x0
  __int64 v104; // x0
  __int64 v105; // x0
  __int64 v106; // x0
  __int64 v107; // x0
  _BYTE *v108; // x0
  __int64 v109; // x0
  __int64 v110; // x0
  __int64 v111; // x0
  __int64 v112; // x0
  __int64 v113; // x0
  __int64 v114; // x0
  __int64 v115; // x0
  __int64 v116; // x0
  _BYTE *v117; // x0
  __int64 v118; // x0
  __int64 v119; // x0
  __int64 v120; // x0
  __int64 v121; // x0
  __int64 v122; // x0
  __int64 v123; // x0
  __int64 v124; // x0
  __int64 v125; // x0
  _BYTE *v126; // x0
  __int64 v127; // x0
  __int64 v128; // x0
  __int64 v129; // x0
  __int64 v130; // x0
  __int64 v131; // x0
  __int64 v132; // x0
  __int64 v133; // x0
  __int64 v134; // x0
  _BYTE *v135; // x0
  __int64 v136; // x0
  __int64 v137; // x0
  __int64 v138; // x0
  __int64 v139; // x0
  __int64 v140; // x0
  __int64 v141; // x0
  __int64 v142; // x0
  __int64 v143; // x0
  _BYTE *v144; // x0
  __int64 v145; // x0
  __int64 v146; // x0
  __int64 v147; // x0
  __int64 v148; // x0
  __int64 v149; // x0
  __int64 v150; // x0
  __int64 v151; // x0
  __int64 v152; // x0
  _BYTE *v153; // x0
  __int64 v154; // x0
  __int64 v155; // x0
  __int64 v156; // x0
  __int64 v157; // x0
  __int64 v158; // x0
  __int64 v159; // x0
  __int64 v160; // x0
  __int64 v161; // x0
  _BYTE *v162; // x0
  __int64 v163; // x0
  __int64 v164; // x0
  __int64 v165; // x0
  __int64 v166; // x0
  __int64 v167; // x0
  __int64 v168; // x0
  __int64 v169; // x0
  __int64 v170; // x0
  _BYTE *v171; // x0
  __int64 v172; // x0
  __int64 v173; // x0
  __int64 v174; // x0
  __int64 v175; // x0
  __int64 v176; // x0
  __int64 v177; // x0
  __int64 v178; // x0
  __int64 v179; // x0
  _BYTE *v180; // x0
  __int64 v181; // x0
  __int64 v182; // x0
  __int64 v183; // x0
  __int64 v184; // x0
  __int64 v185; // x0
  __int64 v186; // x0
  __int64 v187; // x0
  __int64 v188; // x0
  _BYTE *v189; // x0
  __int64 v190; // x0
  __int64 v191; // x0
  __int64 v192; // x0
  __int64 v193; // x0
  __int64 v194; // x0
  __int64 v195; // x0
  __int64 v196; // x0
  __int64 v197; // x0
  _BYTE *v198; // x0
  __int64 v199; // x0
  __int64 v200; // x0
  __int64 v201; // x0
  __int64 v202; // x0
  __int64 v203; // x0
  __int64 v204; // x0
  __int64 v205; // x0
  __int64 v206; // x0
  _BYTE *v207; // x0
  __int64 v208; // x0
  __int64 v209; // x0
  __int64 v210; // x0
  __int64 v211; // x0
  __int64 v212; // x0
  __int64 v213; // x0
  __int64 v214; // x0
  __int64 v215; // x0
  _BYTE *v216; // x0
  __int64 v217; // x0
  __int64 v218; // x0
  __int64 v219; // x0
  __int64 v220; // x0
  __int64 v221; // x0
  __int64 v222; // x0
  __int64 v223; // x0
  __int64 v224; // x0
  _BYTE *v225; // x0
  __int64 v226; // x8
  unsigned __int64 v227; // x19
  unsigned int *uint32be; // x21
  __int64 v229; // x0
  __int64 v230; // x0
  __int64 v231; // x0
  __int64 v232; // x0
  __int64 v233; // x0
  __int64 v234; // x0
  __int64 v235; // x0
  __int64 v236; // x0
  __int64 v237; // x0
  __int64 v238; // x0
  _BYTE *v239; // x0
  unsigned int v241; // [xsp+1Ch] [xbp-54h] BYREF

  v2 = result;
  if ( (*(_QWORD *)result || *(_QWORD *)(result + 8)) && (*(_BYTE *)(result + 16) & 0x10) != 0 )
  {
    if ( *(_BYTE *)(a2 + 288) )
    {
      v3 = ngtcp2_fmt_write_str(*(_QWORD *)(result + 96), "I");
      v4 = ngtcp2_fmt_write_uint64w(v3, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v5 = ngtcp2_fmt_write_str(v4, " 0x");
      v6 = ngtcp2_fmt_write_str(v5, (char *)(v2 + 48));
      v7 = ngtcp2_fmt_write_str(v6, " ");
      v8 = ngtcp2_fmt_write_str(v7, "cry");
      v9 = ngtcp2_fmt_write_str(v8, " ");
      v10 = ngtcp2_fmt_write_str(v9, "remote transport_parameters stateless_reset_token=0x");
      v11 = (_BYTE *)ngtcp2_fmt_write_bhex(v10, a2 + 294, 16);
      *v11 = 0;
      if ( *(_QWORD *)v2 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
          *(_QWORD *)(v2 + 40),
          *(_QWORD *)(v2 + 96),
          &v11[-*(_QWORD *)(v2 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    }
    if ( *(_BYTE *)(a2 + 293) )
    {
      if ( *(_BYTE *)(a2 + 76) )
      {
        v12 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
        v13 = ngtcp2_fmt_write_uint64w(v12, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
        v14 = ngtcp2_fmt_write_str(v13, " 0x");
        v15 = ngtcp2_fmt_write_str(v14, (char *)(v2 + 48));
        v16 = ngtcp2_fmt_write_str(v15, " ");
        v17 = ngtcp2_fmt_write_str(v16, "cry");
        v18 = ngtcp2_fmt_write_str(v17, " ");
        ngtcp2_fmt_write_str(v18, "remote transport_parameters preferred_address.ipv4_addr=");
        v19 = (_BYTE *)ngtcp2_fmt_write_in_addr();
        *v19 = 0;
        if ( *(_QWORD *)v2 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
            *(_QWORD *)(v2 + 40),
            *(_QWORD *)(v2 + 96),
            &v19[-*(_QWORD *)(v2 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
        v20 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
        v21 = ngtcp2_fmt_write_uint64w(v20, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
        v22 = ngtcp2_fmt_write_str(v21, " 0x");
        v23 = ngtcp2_fmt_write_str(v22, (char *)(v2 + 48));
        v24 = ngtcp2_fmt_write_str(v23, " ");
        v25 = ngtcp2_fmt_write_str(v24, "cry");
        v26 = ngtcp2_fmt_write_str(v25, " ");
        v27 = ngtcp2_fmt_write_str(v26, "remote transport_parameters preferred_address.ipv4_port=");
        v28 = (_BYTE *)ngtcp2_fmt_write_uint64(v27, bswap32(*(unsigned __int16 *)(a2 + 34)) >> 16);
        *v28 = 0;
        if ( *(_QWORD *)v2 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
            *(_QWORD *)(v2 + 40),
            *(_QWORD *)(v2 + 96),
            &v28[-*(_QWORD *)(v2 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
      }
      if ( *(_BYTE *)(a2 + 77) )
      {
        v29 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
        v30 = ngtcp2_fmt_write_uint64w(v29, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
        v31 = ngtcp2_fmt_write_str(v30, " 0x");
        v32 = ngtcp2_fmt_write_str(v31, (char *)(v2 + 48));
        v33 = ngtcp2_fmt_write_str(v32, " ");
        v34 = ngtcp2_fmt_write_str(v33, "cry");
        v35 = ngtcp2_fmt_write_str(v34, " ");
        ngtcp2_fmt_write_str(v35, "remote transport_parameters preferred_address.ipv6_addr=");
        v36 = (_BYTE *)ngtcp2_fmt_write_in6_addr();
        *v36 = 0;
        if ( *(_QWORD *)v2 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
            *(_QWORD *)(v2 + 40),
            *(_QWORD *)(v2 + 96),
            &v36[-*(_QWORD *)(v2 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
        v37 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
        v38 = ngtcp2_fmt_write_uint64w(v37, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
        v39 = ngtcp2_fmt_write_str(v38, " 0x");
        v40 = ngtcp2_fmt_write_str(v39, (char *)(v2 + 48));
        v41 = ngtcp2_fmt_write_str(v40, " ");
        v42 = ngtcp2_fmt_write_str(v41, "cry");
        v43 = ngtcp2_fmt_write_str(v42, " ");
        v44 = ngtcp2_fmt_write_str(v43, "remote transport_parameters preferred_address.ipv6_port=");
        v45 = (_BYTE *)ngtcp2_fmt_write_uint64(v44, bswap32(*(unsigned __int16 *)(a2 + 50)) >> 16);
        *v45 = 0;
        if ( *(_QWORD *)v2 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
            *(_QWORD *)(v2 + 40),
            *(_QWORD *)(v2 + 96),
            &v45[-*(_QWORD *)(v2 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
      }
      v46 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
      v47 = ngtcp2_fmt_write_uint64w(v46, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v48 = ngtcp2_fmt_write_str(v47, " 0x");
      v49 = ngtcp2_fmt_write_str(v48, (char *)(v2 + 48));
      v50 = ngtcp2_fmt_write_str(v49, " ");
      v51 = ngtcp2_fmt_write_str(v50, "cry");
      v52 = ngtcp2_fmt_write_str(v51, " ");
      v53 = ngtcp2_fmt_write_str(v52, "remote transport_parameters preferred_address.cid=0x");
      v54 = (_BYTE *)ngtcp2_fmt_write_cid(v53, (_QWORD *)a2);
      *v54 = 0;
      if ( *(_QWORD *)v2 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
          *(_QWORD *)(v2 + 40),
          *(_QWORD *)(v2 + 96),
          &v54[-*(_QWORD *)(v2 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
      v55 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
      v56 = ngtcp2_fmt_write_uint64w(v55, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v57 = ngtcp2_fmt_write_str(v56, " 0x");
      v58 = ngtcp2_fmt_write_str(v57, (char *)(v2 + 48));
      v59 = ngtcp2_fmt_write_str(v58, " ");
      v60 = ngtcp2_fmt_write_str(v59, "cry");
      v61 = ngtcp2_fmt_write_str(v60, " ");
      v62 = ngtcp2_fmt_write_str(v61, "remote transport_parameters preferred_address.stateless_reset_token=0x");
      v63 = (_BYTE *)ngtcp2_fmt_write_bhex(v62, a2 + 78, 16);
      *v63 = 0;
      if ( *(_QWORD *)v2 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
          *(_QWORD *)(v2 + 40),
          *(_QWORD *)(v2 + 96),
          &v63[-*(_QWORD *)(v2 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    }
    if ( *(_BYTE *)(a2 + 290) )
    {
      v64 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
      v65 = ngtcp2_fmt_write_uint64w(v64, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v66 = ngtcp2_fmt_write_str(v65, " 0x");
      v67 = ngtcp2_fmt_write_str(v66, (char *)(v2 + 48));
      v68 = ngtcp2_fmt_write_str(v67, " ");
      v69 = ngtcp2_fmt_write_str(v68, "cry");
      v70 = ngtcp2_fmt_write_str(v69, " ");
      v71 = ngtcp2_fmt_write_str(v70, "remote transport_parameters original_destination_connection_id=0x");
      v72 = (_BYTE *)ngtcp2_fmt_write_cid(v71, (_QWORD *)(a2 + 96));
      *v72 = 0;
      if ( *(_QWORD *)v2 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
          *(_QWORD *)(v2 + 40),
          *(_QWORD *)(v2 + 96),
          &v72[-*(_QWORD *)(v2 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    }
    if ( *(_BYTE *)(a2 + 292) )
    {
      v73 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
      v74 = ngtcp2_fmt_write_uint64w(v73, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v75 = ngtcp2_fmt_write_str(v74, " 0x");
      v76 = ngtcp2_fmt_write_str(v75, (char *)(v2 + 48));
      v77 = ngtcp2_fmt_write_str(v76, " ");
      v78 = ngtcp2_fmt_write_str(v77, "cry");
      v79 = ngtcp2_fmt_write_str(v78, " ");
      v80 = ngtcp2_fmt_write_str(v79, "remote transport_parameters retry_source_connection_id=0x");
      v81 = (_BYTE *)ngtcp2_fmt_write_cid(v80, (_QWORD *)(a2 + 160));
      *v81 = 0;
      if ( *(_QWORD *)v2 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
          *(_QWORD *)(v2 + 40),
          *(_QWORD *)(v2 + 96),
          &v81[-*(_QWORD *)(v2 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    }
    if ( *(_BYTE *)(a2 + 291) )
    {
      v82 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
      v83 = ngtcp2_fmt_write_uint64w(v82, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v84 = ngtcp2_fmt_write_str(v83, " 0x");
      v85 = ngtcp2_fmt_write_str(v84, (char *)(v2 + 48));
      v86 = ngtcp2_fmt_write_str(v85, " ");
      v87 = ngtcp2_fmt_write_str(v86, "cry");
      v88 = ngtcp2_fmt_write_str(v87, " ");
      v89 = ngtcp2_fmt_write_str(v88, "remote transport_parameters initial_source_connection_id=0x");
      v90 = (_BYTE *)ngtcp2_fmt_write_cid(v89, (_QWORD *)(a2 + 128));
      *v90 = 0;
      if ( *(_QWORD *)v2 )
        (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
          *(_QWORD *)(v2 + 40),
          *(_QWORD *)(v2 + 96),
          &v90[-*(_QWORD *)(v2 + 96)]);
      else
        (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    }
    v91 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v92 = ngtcp2_fmt_write_uint64w(v91, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v93 = ngtcp2_fmt_write_str(v92, " 0x");
    v94 = ngtcp2_fmt_write_str(v93, (char *)(v2 + 48));
    v95 = ngtcp2_fmt_write_str(v94, " ");
    v96 = ngtcp2_fmt_write_str(v95, "cry");
    v97 = ngtcp2_fmt_write_str(v96, " ");
    v98 = ngtcp2_fmt_write_str(v97, "remote transport_parameters initial_max_stream_data_bidi_local=");
    v99 = (_BYTE *)ngtcp2_fmt_write_uint64(v98, *(_QWORD *)(a2 + 192));
    *v99 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v99[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v100 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v101 = ngtcp2_fmt_write_uint64w(v100, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v102 = ngtcp2_fmt_write_str(v101, " 0x");
    v103 = ngtcp2_fmt_write_str(v102, (char *)(v2 + 48));
    v104 = ngtcp2_fmt_write_str(v103, " ");
    v105 = ngtcp2_fmt_write_str(v104, "cry");
    v106 = ngtcp2_fmt_write_str(v105, " ");
    v107 = ngtcp2_fmt_write_str(v106, "remote transport_parameters initial_max_stream_data_bidi_remote=");
    v108 = (_BYTE *)ngtcp2_fmt_write_uint64(v107, *(_QWORD *)(a2 + 200));
    *v108 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v108[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v109 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v110 = ngtcp2_fmt_write_uint64w(v109, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v111 = ngtcp2_fmt_write_str(v110, " 0x");
    v112 = ngtcp2_fmt_write_str(v111, (char *)(v2 + 48));
    v113 = ngtcp2_fmt_write_str(v112, " ");
    v114 = ngtcp2_fmt_write_str(v113, "cry");
    v115 = ngtcp2_fmt_write_str(v114, " ");
    v116 = ngtcp2_fmt_write_str(v115, "remote transport_parameters initial_max_stream_data_uni=");
    v117 = (_BYTE *)ngtcp2_fmt_write_uint64(v116, *(_QWORD *)(a2 + 208));
    *v117 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v117[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v118 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v119 = ngtcp2_fmt_write_uint64w(v118, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v120 = ngtcp2_fmt_write_str(v119, " 0x");
    v121 = ngtcp2_fmt_write_str(v120, (char *)(v2 + 48));
    v122 = ngtcp2_fmt_write_str(v121, " ");
    v123 = ngtcp2_fmt_write_str(v122, "cry");
    v124 = ngtcp2_fmt_write_str(v123, " ");
    v125 = ngtcp2_fmt_write_str(v124, "remote transport_parameters initial_max_data=");
    v126 = (_BYTE *)ngtcp2_fmt_write_uint64(v125, *(_QWORD *)(a2 + 216));
    *v126 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v126[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v127 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v128 = ngtcp2_fmt_write_uint64w(v127, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v129 = ngtcp2_fmt_write_str(v128, " 0x");
    v130 = ngtcp2_fmt_write_str(v129, (char *)(v2 + 48));
    v131 = ngtcp2_fmt_write_str(v130, " ");
    v132 = ngtcp2_fmt_write_str(v131, "cry");
    v133 = ngtcp2_fmt_write_str(v132, " ");
    v134 = ngtcp2_fmt_write_str(v133, "remote transport_parameters initial_max_streams_bidi=");
    v135 = (_BYTE *)ngtcp2_fmt_write_uint64(v134, *(_QWORD *)(a2 + 224));
    *v135 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v135[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v136 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v137 = ngtcp2_fmt_write_uint64w(v136, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v138 = ngtcp2_fmt_write_str(v137, " 0x");
    v139 = ngtcp2_fmt_write_str(v138, (char *)(v2 + 48));
    v140 = ngtcp2_fmt_write_str(v139, " ");
    v141 = ngtcp2_fmt_write_str(v140, "cry");
    v142 = ngtcp2_fmt_write_str(v141, " ");
    v143 = ngtcp2_fmt_write_str(v142, "remote transport_parameters initial_max_streams_uni=");
    v144 = (_BYTE *)ngtcp2_fmt_write_uint64(v143, *(_QWORD *)(a2 + 232));
    *v144 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v144[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v145 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v146 = ngtcp2_fmt_write_uint64w(v145, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v147 = ngtcp2_fmt_write_str(v146, " 0x");
    v148 = ngtcp2_fmt_write_str(v147, (char *)(v2 + 48));
    v149 = ngtcp2_fmt_write_str(v148, " ");
    v150 = ngtcp2_fmt_write_str(v149, "cry");
    v151 = ngtcp2_fmt_write_str(v150, " ");
    v152 = ngtcp2_fmt_write_str(v151, "remote transport_parameters max_idle_timeout=");
    v153 = (_BYTE *)ngtcp2_fmt_write_uint64(v152, *(_QWORD *)(a2 + 240) / 0xF4240uLL);
    *v153 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v153[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v154 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v155 = ngtcp2_fmt_write_uint64w(v154, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v156 = ngtcp2_fmt_write_str(v155, " 0x");
    v157 = ngtcp2_fmt_write_str(v156, (char *)(v2 + 48));
    v158 = ngtcp2_fmt_write_str(v157, " ");
    v159 = ngtcp2_fmt_write_str(v158, "cry");
    v160 = ngtcp2_fmt_write_str(v159, " ");
    v161 = ngtcp2_fmt_write_str(v160, "remote transport_parameters max_udp_payload_size=");
    v162 = (_BYTE *)ngtcp2_fmt_write_uint64(v161, *(_QWORD *)(a2 + 248));
    *v162 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v162[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v163 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v164 = ngtcp2_fmt_write_uint64w(v163, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v165 = ngtcp2_fmt_write_str(v164, " 0x");
    v166 = ngtcp2_fmt_write_str(v165, (char *)(v2 + 48));
    v167 = ngtcp2_fmt_write_str(v166, " ");
    v168 = ngtcp2_fmt_write_str(v167, "cry");
    v169 = ngtcp2_fmt_write_str(v168, " ");
    v170 = ngtcp2_fmt_write_str(v169, "remote transport_parameters ack_delay_exponent=");
    v171 = (_BYTE *)ngtcp2_fmt_write_uint64(v170, *(_QWORD *)(a2 + 264));
    *v171 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v171[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v172 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v173 = ngtcp2_fmt_write_uint64w(v172, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v174 = ngtcp2_fmt_write_str(v173, " 0x");
    v175 = ngtcp2_fmt_write_str(v174, (char *)(v2 + 48));
    v176 = ngtcp2_fmt_write_str(v175, " ");
    v177 = ngtcp2_fmt_write_str(v176, "cry");
    v178 = ngtcp2_fmt_write_str(v177, " ");
    v179 = ngtcp2_fmt_write_str(v178, "remote transport_parameters max_ack_delay=");
    v180 = (_BYTE *)ngtcp2_fmt_write_uint64(v179, *(_QWORD *)(a2 + 272) / 0xF4240uLL);
    *v180 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v180[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v181 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v182 = ngtcp2_fmt_write_uint64w(v181, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v183 = ngtcp2_fmt_write_str(v182, " 0x");
    v184 = ngtcp2_fmt_write_str(v183, (char *)(v2 + 48));
    v185 = ngtcp2_fmt_write_str(v184, " ");
    v186 = ngtcp2_fmt_write_str(v185, "cry");
    v187 = ngtcp2_fmt_write_str(v186, " ");
    v188 = ngtcp2_fmt_write_str(v187, "remote transport_parameters active_connection_id_limit=");
    v189 = (_BYTE *)ngtcp2_fmt_write_uint64(v188, *(_QWORD *)(a2 + 256));
    *v189 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v189[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v190 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v191 = ngtcp2_fmt_write_uint64w(v190, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v192 = ngtcp2_fmt_write_str(v191, " 0x");
    v193 = ngtcp2_fmt_write_str(v192, (char *)(v2 + 48));
    v194 = ngtcp2_fmt_write_str(v193, " ");
    v195 = ngtcp2_fmt_write_str(v194, "cry");
    v196 = ngtcp2_fmt_write_str(v195, " ");
    v197 = ngtcp2_fmt_write_str(v196, "remote transport_parameters disable_active_migration=");
    v198 = (_BYTE *)ngtcp2_fmt_write_uint64(v197, *(unsigned __int8 *)(a2 + 289));
    *v198 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v198[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v199 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v200 = ngtcp2_fmt_write_uint64w(v199, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v201 = ngtcp2_fmt_write_str(v200, " 0x");
    v202 = ngtcp2_fmt_write_str(v201, (char *)(v2 + 48));
    v203 = ngtcp2_fmt_write_str(v202, " ");
    v204 = ngtcp2_fmt_write_str(v203, "cry");
    v205 = ngtcp2_fmt_write_str(v204, " ");
    v206 = ngtcp2_fmt_write_str(v205, "remote transport_parameters max_datagram_frame_size=");
    v207 = (_BYTE *)ngtcp2_fmt_write_uint64(v206, *(_QWORD *)(a2 + 280));
    *v207 = 0;
    if ( *(_QWORD *)v2 )
      (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
        *(_QWORD *)(v2 + 40),
        *(_QWORD *)(v2 + 96),
        &v207[-*(_QWORD *)(v2 + 96)]);
    else
      (*(void (**)(_QWORD, const char *, ...))(v2 + 8))(*(_QWORD *)(v2 + 40), "%s", *(const char **)(v2 + 96));
    v208 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
    v209 = ngtcp2_fmt_write_uint64w(v208, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
    v210 = ngtcp2_fmt_write_str(v209, " 0x");
    v211 = ngtcp2_fmt_write_str(v210, (char *)(v2 + 48));
    v212 = ngtcp2_fmt_write_str(v211, " ");
    v213 = ngtcp2_fmt_write_str(v212, "cry");
    v214 = ngtcp2_fmt_write_str(v213, " ");
    v215 = ngtcp2_fmt_write_str(v214, "remote transport_parameters grease_quic_bit=");
    v216 = (_BYTE *)ngtcp2_fmt_write_uint64(v215, *(unsigned __int8 *)(a2 + 310));
    *v216 = 0;
    if ( *(_QWORD *)v2 )
      result = (*(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
                 *(_QWORD *)(v2 + 40),
                 *(_QWORD *)(v2 + 96),
                 &v216[-*(_QWORD *)(v2 + 96)]);
    else
      result = (*(__int64 (**)(_QWORD, const char *, ...))(v2 + 8))(
                 *(_QWORD *)(v2 + 40),
                 "%s",
                 *(const char **)(v2 + 96));
    if ( *(_BYTE *)(a2 + 336) )
    {
      v217 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
      v218 = ngtcp2_fmt_write_uint64w(v217, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
      v219 = ngtcp2_fmt_write_str(v218, " 0x");
      v220 = ngtcp2_fmt_write_str(v219, (char *)(v2 + 48));
      v221 = ngtcp2_fmt_write_str(v220, " ");
      v222 = ngtcp2_fmt_write_str(v221, "cry");
      v223 = ngtcp2_fmt_write_str(v222, " ");
      v224 = ngtcp2_fmt_write_str(v223, "remote transport_parameters version_information.chosen_version=0x");
      v225 = (_BYTE *)ngtcp2_fmt_write_hexw(v224, *(unsigned int *)(a2 + 312), 8u);
      *v225 = 0;
      if ( *(_QWORD *)v2 )
        result = (*(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
                   *(_QWORD *)(v2 + 40),
                   *(_QWORD *)(v2 + 96),
                   &v225[-*(_QWORD *)(v2 + 96)]);
      else
        result = (*(__int64 (**)(_QWORD, const char *, ...))(v2 + 8))(
                   *(_QWORD *)(v2 + 40),
                   "%s",
                   *(const char **)(v2 + 96));
      v226 = *(_QWORD *)(a2 + 328);
      if ( (v226 & 3) != 0 )
        sub_10052AAD0(result);
      if ( v226 )
      {
        v227 = 0;
        uint32be = *(unsigned int **)(a2 + 320);
        do
        {
          uint32be = ngtcp2_get_uint32be(&v241, uint32be);
          v229 = ngtcp2_fmt_write_str(*(_QWORD *)(v2 + 96), "I");
          v230 = ngtcp2_fmt_write_uint64w(v229, (*(_QWORD *)(v2 + 32) - *(_QWORD *)(v2 + 24)) / 0xF4240uLL, 8u);
          v231 = ngtcp2_fmt_write_str(v230, " 0x");
          v232 = ngtcp2_fmt_write_str(v231, (char *)(v2 + 48));
          v233 = ngtcp2_fmt_write_str(v232, " ");
          v234 = ngtcp2_fmt_write_str(v233, "cry");
          v235 = ngtcp2_fmt_write_str(v234, " ");
          v236 = ngtcp2_fmt_write_str(v235, "remote transport_parameters version_information.available_versions[");
          v237 = ngtcp2_fmt_write_uint64(v236, v227 >> 2);
          v238 = ngtcp2_fmt_write_str(v237, "]=0x");
          v239 = (_BYTE *)ngtcp2_fmt_write_hexw(v238, v241, 8u);
          *v239 = 0;
          if ( *(_QWORD *)v2 )
            result = (*(__int64 (__fastcall **)(_QWORD, _QWORD, _BYTE *))v2)(
                       *(_QWORD *)(v2 + 40),
                       *(_QWORD *)(v2 + 96),
                       &v239[-*(_QWORD *)(v2 + 96)]);
          else
            result = (*(__int64 (**)(_QWORD, const char *, ...))(v2 + 8))(
                       *(_QWORD *)(v2 + 40),
                       "%s",
                       *(const char **)(v2 + 96));
          v227 += 4LL;
        }
        while ( v227 < *(_QWORD *)(a2 + 328) );
      }
    }
  }
  return result;
}
