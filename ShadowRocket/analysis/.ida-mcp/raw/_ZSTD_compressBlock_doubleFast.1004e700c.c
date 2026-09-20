// _ZSTD_compressBlock_doubleFast @ 0x1004e700c
unsigned __int64 __fastcall ZSTD_compressBlock_doubleFast(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        _OWORD *a4,
        __int64 a5)
{
  unsigned __int8 *v5; // x21
  __int64 v6; // x5
  int v7; // w12
  __int64 v8; // x28
  int v9; // w11
  __int64 v10; // x19
  int v11; // w10
  __int64 v12; // x26
  int v13; // w8
  unsigned int v14; // w13
  unsigned int v15; // w14
  _BOOL4 v16; // w9
  __int64 v17; // x8
  _BOOL4 v18; // w15
  unsigned __int64 v19; // x6
  unsigned int v20; // w0
  unsigned int v21; // w17
  unsigned __int8 *v22; // x9
  int v23; // w8
  _BOOL4 v24; // w16
  unsigned int v25; // w13
  unsigned int v26; // w14
  signed __int64 v27; // x24
  signed __int64 v28; // x22
  unsigned __int64 v30; // x25
  unsigned __int64 v31; // x17
  __int64 v32; // x13
  unsigned __int64 v33; // x10
  __int64 v34; // x14
  unsigned __int64 *v35; // x12
  unsigned __int64 v36; // x11
  unsigned __int64 v37; // x15
  __int64 v38; // x1
  int v39; // w27
  unsigned __int8 *v40; // x23
  unsigned __int64 *v41; // x14
  unsigned __int64 *v43; // x13
  unsigned __int64 *v44; // x0
  char *v52; // x8
  unsigned __int8 *v53; // x10
  __int64 v54; // x10
  __int64 v55; // x11
  unsigned __int16 *v56; // x9
  unsigned __int64 v57; // x3
  __int64 v58; // x12
  __int64 v59; // t1
  __int64 v60; // x13
  __int64 v61; // t1
  unsigned __int64 v62; // x11
  char *v63; // x13
  unsigned __int16 *v64; // x15
  unsigned __int64 v65; // x1
  __int64 v66; // x16
  unsigned __int16 *v67; // x14
  __int64 v68; // x17
  __int64 v69; // t1
  __int64 v70; // x0
  __int64 v71; // t1
  unsigned __int64 v72; // x13
  char *v73; // x16
  __int64 *v74; // x0
  unsigned __int64 v75; // x4
  __int64 v76; // x2
  unsigned __int16 *v77; // x17
  __int64 v78; // x1
  __int64 v79; // t1
  __int64 v80; // x3
  __int64 v81; // t1
  unsigned __int64 v82; // x16
  __int64 v83; // x12
  _OWORD *v84; // x0
  unsigned __int64 v85; // x20
  __int64 v86; // x8
  __int64 v87; // x9
  unsigned __int64 v88; // x8
  _OWORD *v89; // x9
  __int128 *v90; // x10
  __int128 v91; // t1
  unsigned __int64 v92; // x20
  __int16 v93; // w9
  signed __int64 v94; // x2
  unsigned __int64 v95; // x10
  unsigned __int8 *v96; // x13
  unsigned __int8 *v97; // x9
  unsigned __int8 *v98; // x12
  char *v99; // x15
  unsigned __int16 *v100; // x16
  __int64 v101; // x16
  __int64 v102; // x17
  unsigned __int16 *v103; // x14
  __int64 v104; // x0
  __int64 v105; // t1
  __int64 v106; // x1
  __int64 v107; // t1
  unsigned __int64 v108; // x14
  unsigned __int64 v109; // x14
  unsigned __int8 *v110; // x9
  __int64 v111; // x24
  _OWORD *v112; // x0
  unsigned __int8 *v113; // x1
  signed __int64 v114; // x21
  __int64 v115; // x9
  unsigned __int64 v116; // x8
  _OWORD *v117; // x9
  __int128 *v118; // x10
  __int128 v119; // t1
  __int64 v120; // x10
  signed __int64 v121; // x20
  __int64 v122; // x9
  char *v123; // x8
  unsigned __int8 *v124; // x10
  __int64 v125; // x11
  unsigned __int16 *v126; // x9
  __int64 v127; // x12
  __int64 v128; // t1
  __int64 v129; // x13
  __int64 v130; // t1
  unsigned __int64 v131; // x22
  __int64 v132; // x9
  _OWORD *v133; // x0
  __int64 v134; // x8
  unsigned __int64 v135; // x10
  unsigned __int64 v136; // x9
  unsigned __int64 v137; // x9
  unsigned __int64 v138; // x25
  unsigned __int64 v139; // x17
  __int64 v140; // x13
  unsigned __int64 v141; // x10
  __int64 v142; // x14
  unsigned __int64 *v143; // x12
  unsigned __int64 v144; // x11
  unsigned __int64 v145; // x15
  __int64 v146; // x1
  int v147; // w27
  unsigned __int8 *v148; // x23
  unsigned __int64 *v149; // x14
  unsigned __int64 *v151; // x13
  unsigned __int64 *v152; // x0
  char *v157; // x8
  unsigned __int8 *v158; // x10
  __int64 v159; // x10
  __int64 v160; // x11
  _DWORD *v161; // x9
  unsigned __int64 v162; // x3
  __int64 v163; // x12
  __int64 v164; // t1
  __int64 v165; // x13
  __int64 v166; // t1
  unsigned __int64 v167; // x11
  char *v168; // x13
  _DWORD *v169; // x15
  unsigned __int64 v170; // x1
  __int64 v171; // x16
  _DWORD *v172; // x14
  __int64 v173; // x17
  __int64 v174; // t1
  __int64 v175; // x0
  __int64 v176; // t1
  unsigned __int64 v177; // x13
  char *v178; // x16
  _DWORD *v179; // x0
  unsigned __int64 v180; // x4
  __int64 v181; // x2
  _DWORD *v182; // x17
  __int64 v183; // x1
  __int64 v184; // t1
  __int64 v185; // x3
  __int64 v186; // t1
  unsigned __int64 v187; // x16
  __int64 v188; // x12
  _OWORD *v189; // x0
  unsigned __int64 v190; // x20
  __int64 v191; // x8
  __int64 v192; // x9
  unsigned __int64 v193; // x8
  _OWORD *v194; // x9
  __int128 *v195; // x10
  __int128 v196; // t1
  unsigned __int64 v197; // x20
  __int16 v198; // w9
  signed __int64 v199; // x2
  unsigned __int64 v200; // x10
  unsigned __int8 *v201; // x13
  unsigned __int8 *v202; // x9
  unsigned __int8 *v203; // x12
  char *v204; // x15
  _DWORD *v205; // x16
  __int64 v206; // x16
  __int64 v207; // x17
  _DWORD *v208; // x14
  __int64 v209; // x0
  __int64 v210; // t1
  __int64 v211; // x1
  __int64 v212; // t1
  unsigned __int64 v213; // x14
  unsigned __int64 v214; // x14
  unsigned __int8 *v215; // x9
  __int64 v216; // x24
  _OWORD *v217; // x0
  unsigned __int8 *v218; // x1
  signed __int64 v219; // x21
  __int64 v220; // x9
  unsigned __int64 v221; // x8
  _OWORD *v222; // x9
  __int128 *v223; // x10
  __int128 v224; // t1
  __int64 v225; // x9
  char *v226; // x8
  unsigned __int8 *v227; // x10
  __int64 v228; // x11
  _DWORD *v229; // x9
  __int64 v230; // x12
  __int64 v231; // t1
  __int64 v232; // x13
  __int64 v233; // t1
  unsigned __int64 v234; // x22
  __int64 v235; // x9
  _OWORD *v236; // x0
  __int64 v237; // x8
  unsigned __int64 v238; // x10
  unsigned __int64 v239; // x9
  unsigned __int64 v240; // x9
  unsigned __int64 v241; // x25
  unsigned __int64 v242; // x17
  __int64 v243; // x13
  unsigned __int64 v244; // x10
  __int64 v245; // x14
  unsigned __int64 *v246; // x12
  unsigned __int64 v247; // x11
  unsigned __int64 v248; // x15
  __int64 v249; // x1
  int v250; // w27
  unsigned __int8 *v251; // x23
  unsigned __int64 *v252; // x14
  unsigned __int64 *v254; // x13
  unsigned __int64 *v255; // x0
  char *v260; // x8
  unsigned __int8 *v261; // x10
  __int64 v262; // x10
  __int64 v263; // x11
  _DWORD *v264; // x9
  unsigned __int64 v265; // x3
  __int64 v266; // x12
  __int64 v267; // t1
  __int64 v268; // x13
  __int64 v269; // t1
  unsigned __int64 v270; // x11
  char *v271; // x13
  _DWORD *v272; // x15
  unsigned __int64 v273; // x1
  __int64 v274; // x16
  _DWORD *v275; // x14
  __int64 v276; // x17
  __int64 v277; // t1
  __int64 v278; // x0
  __int64 v279; // t1
  unsigned __int64 v280; // x13
  char *v281; // x16
  _DWORD *v282; // x0
  unsigned __int64 v283; // x4
  __int64 v284; // x2
  _DWORD *v285; // x17
  __int64 v286; // x1
  __int64 v287; // t1
  __int64 v288; // x3
  __int64 v289; // t1
  unsigned __int64 v290; // x16
  __int64 v291; // x12
  _OWORD *v292; // x0
  unsigned __int64 v293; // x20
  __int64 v294; // x8
  __int64 v295; // x9
  unsigned __int64 v296; // x8
  _OWORD *v297; // x9
  __int128 *v298; // x10
  __int128 v299; // t1
  unsigned __int64 v300; // x20
  __int16 v301; // w9
  signed __int64 v302; // x2
  unsigned __int64 v303; // x10
  unsigned __int8 *v304; // x13
  unsigned __int8 *v305; // x9
  unsigned __int8 *v306; // x12
  char *v307; // x15
  _DWORD *v308; // x16
  __int64 v309; // x16
  __int64 v310; // x17
  _DWORD *v311; // x14
  __int64 v312; // x0
  __int64 v313; // t1
  __int64 v314; // x1
  __int64 v315; // t1
  unsigned __int64 v316; // x14
  unsigned __int64 v317; // x14
  unsigned __int8 *v318; // x9
  __int64 v319; // x24
  _OWORD *v320; // x0
  unsigned __int8 *v321; // x1
  signed __int64 v322; // x21
  __int64 v323; // x9
  unsigned __int64 v324; // x8
  _OWORD *v325; // x9
  __int128 *v326; // x10
  __int128 v327; // t1
  __int64 v328; // x9
  char *v329; // x8
  unsigned __int8 *v330; // x10
  __int64 v331; // x11
  _DWORD *v332; // x9
  __int64 v333; // x12
  __int64 v334; // t1
  __int64 v335; // x13
  __int64 v336; // t1
  unsigned __int64 v337; // x22
  __int64 v338; // x9
  _OWORD *v339; // x0
  __int64 v340; // x8
  unsigned __int64 v341; // x10
  unsigned __int64 v342; // x9
  unsigned __int64 v343; // x9
  unsigned int v344; // w9
  unsigned int v345; // w8
  bool v346; // cc
  unsigned __int64 v348; // x25
  unsigned __int64 v349; // x17
  __int64 v350; // x15
  unsigned __int64 v351; // x10
  __int64 v352; // x14
  unsigned __int64 *v353; // x12
  unsigned __int64 v354; // x11
  unsigned int v355; // w13
  __int64 v356; // x1
  int v357; // w27
  unsigned __int8 *v358; // x23
  unsigned __int64 *v359; // x2
  unsigned __int64 *v360; // x13
  unsigned __int64 *v362; // x13
  char *v367; // x8
  unsigned __int8 *v368; // x10
  __int64 v369; // x10
  __int64 v370; // x11
  _DWORD *v371; // x9
  unsigned __int64 v372; // x3
  __int64 v373; // x12
  __int64 v374; // t1
  __int64 v375; // x13
  __int64 v376; // t1
  unsigned __int64 v377; // x11
  char *v378; // x13
  _DWORD *v379; // x15
  unsigned __int64 v380; // x1
  __int64 v381; // x16
  _DWORD *v382; // x14
  __int64 v383; // x17
  __int64 v384; // t1
  __int64 v385; // x0
  __int64 v386; // t1
  unsigned __int64 v387; // x13
  char *v388; // x16
  _DWORD *v389; // x0
  unsigned __int64 v390; // x4
  __int64 v391; // x2
  _DWORD *v392; // x17
  __int64 v393; // x1
  __int64 v394; // t1
  __int64 v395; // x3
  __int64 v396; // t1
  unsigned __int64 v397; // x16
  __int64 v398; // x12
  _OWORD *v399; // x0
  unsigned __int64 v400; // x20
  __int64 v401; // x8
  __int64 v402; // x9
  unsigned __int64 v403; // x8
  _OWORD *v404; // x9
  __int128 *v405; // x10
  __int128 v406; // t1
  unsigned __int64 v407; // x20
  __int16 v408; // w9
  signed __int64 v409; // x2
  unsigned __int64 v410; // x10
  unsigned __int8 *v411; // x13
  unsigned __int8 *v412; // x9
  unsigned __int8 *v413; // x12
  char *v414; // x15
  _DWORD *v415; // x16
  __int64 v416; // x16
  __int64 v417; // x17
  _DWORD *v418; // x14
  __int64 v419; // x0
  __int64 v420; // t1
  __int64 v421; // x1
  __int64 v422; // t1
  unsigned __int64 v423; // x14
  unsigned __int64 v424; // x14
  unsigned __int8 *v425; // x9
  __int64 v426; // x24
  _OWORD *v427; // x0
  unsigned __int8 *v428; // x1
  signed __int64 v429; // x21
  __int64 v430; // x9
  unsigned __int64 v431; // x8
  _OWORD *v432; // x9
  __int128 *v433; // x10
  __int128 v434; // t1
  char *v435; // x9
  unsigned __int8 *v436; // x11
  __int64 v437; // x12
  _DWORD *v438; // x10
  __int64 v439; // x13
  __int64 v440; // t1
  __int64 v441; // x14
  __int64 v442; // t1
  unsigned __int64 v443; // x22
  _OWORD *v444; // x0
  __int64 v445; // x8
  unsigned __int64 v446; // x10
  unsigned __int64 v447; // x9
  unsigned __int64 v448; // x9
  unsigned __int64 v449; // [xsp+10h] [xbp-E0h]
  unsigned __int64 v450; // [xsp+10h] [xbp-E0h]
  unsigned __int64 v451; // [xsp+10h] [xbp-E0h]
  unsigned __int64 v452; // [xsp+10h] [xbp-E0h]
  unsigned __int64 v453; // [xsp+20h] [xbp-D0h]
  unsigned int v454; // [xsp+2Ch] [xbp-C4h]
  unsigned int v455; // [xsp+30h] [xbp-C0h]
  unsigned int v456; // [xsp+34h] [xbp-BCh]
  unsigned __int64 v458; // [xsp+40h] [xbp-B0h]
  unsigned __int64 v459; // [xsp+40h] [xbp-B0h]
  unsigned __int64 v460; // [xsp+40h] [xbp-B0h]
  unsigned __int64 v461; // [xsp+40h] [xbp-B0h]
  unsigned int v462; // [xsp+50h] [xbp-A0h]
  char v463; // [xsp+58h] [xbp-98h]
  char v464; // [xsp+58h] [xbp-98h]
  char v465; // [xsp+58h] [xbp-98h]
  char v466; // [xsp+58h] [xbp-98h]
  char v467; // [xsp+60h] [xbp-90h]
  char v468; // [xsp+60h] [xbp-90h]
  char v469; // [xsp+60h] [xbp-90h]
  char v470; // [xsp+60h] [xbp-90h]
  __int64 v471; // [xsp+68h] [xbp-88h]
  unsigned __int64 v473; // [xsp+78h] [xbp-78h]
  unsigned __int64 v474; // [xsp+80h] [xbp-70h] BYREF
  __int16 v475; // [xsp+88h] [xbp-68h]

  v5 = (unsigned __int8 *)a4;
  v6 = a2;
  v7 = *(_DWORD *)(a1 + 272);
  v8 = *(_QWORD *)(a1 + 112);
  v9 = *(_DWORD *)(a1 + 264);
  v10 = *(_QWORD *)(a1 + 128);
  v11 = *(_DWORD *)(a1 + 260);
  v12 = *(_QWORD *)(a1 + 8);
  v13 = (_DWORD)a4 + a5 - v12;
  v14 = 1 << *(_DWORD *)(a1 + 256);
  v15 = *(_DWORD *)(a1 + 24);
  v16 = v13 - v15 > v14;
  LODWORD(v17) = v13 - v14;
  v18 = *(_DWORD *)(a1 + 40) == 0;
  if ( v18 && v16 )
    v17 = (unsigned int)v17;
  else
    v17 = v15;
  v462 = v17;
  v473 = (unsigned __int64)a4 + a5;
  v19 = (unsigned __int64)a4 + a5 - 8;
  v21 = *a3;
  v20 = a3[1];
  v453 = v12 + v17;
  if ( (_OWORD *)(v12 + v17) == a4 )
    v22 = (unsigned __int8 *)a4 + 1;
  else
    v22 = (unsigned __int8 *)a4;
  v23 = (_DWORD)v22 - v12;
  v24 = (_DWORD)v22 - (_DWORD)v12 - v15 > v14;
  v25 = (_DWORD)v22 - v12 - v14;
  if ( !v18 || !v24 )
    v25 = v15;
  v26 = v23 - v25;
  if ( v20 <= v23 - v25 )
    v27 = v20;
  else
    v27 = 0;
  if ( v21 <= v26 )
    v28 = v21;
  else
    v28 = 0;
  _X8 = v22 + 1;
  v471 = (__int64)a4 + a5 - 8;
  v455 = a3[1];
  v456 = *a3;
  v454 = v26;
  if ( v7 == 5 )
  {
    v475 = -19230;
    v474 = 0xF0DEBC9A78563412LL;
    if ( (unsigned __int64)_X8 <= v19 )
    {
      v465 = 64 - v9;
      v469 = 64 - v11;
      v241 = v473 - 7;
      v451 = v473 - 1;
      v460 = v473 - 3;
      while ( 1 )
      {
        v242 = (unsigned __int64)(v22 + 256);
        v243 = *(_QWORD *)v22;
        v244 = (0xCF1BBCDCB7A56463LL * *(_QWORD *)v22) >> v465;
        v245 = *(unsigned int *)(v8 + 4 * v244);
        v246 = (unsigned __int64 *)(v12 + v245);
        v247 = 1;
        while ( 1 )
        {
          v248 = (0xCF1BBCDCBB000000LL * v243) >> v469;
          v249 = *(unsigned int *)(v10 + 4 * v248);
          v250 = (_DWORD)v22 - v12;
          *(_DWORD *)(v10 + 4 * v248) = (_DWORD)v22 - v12;
          *(_DWORD *)(v8 + 4 * v244) = (_DWORD)v22 - v12;
          if ( (_DWORD)v28 )
          {
            v251 = v22 + 1;
            if ( *(_DWORD *)&v22[-(unsigned int)v28 + 1] == *(_DWORD *)(v22 + 1) )
            {
              v260 = (char *)(v22 + 5);
              v261 = &v22[-(unsigned int)v28 + 5];
              if ( v241 <= (unsigned __int64)(v22 + 5) )
              {
                v264 = v22 + 5;
                v265 = v473 - 32;
LABEL_414:
                if ( (unsigned __int64)v264 < v460 && *(_DWORD *)v261 == *v264 )
                {
                  v261 += 4;
                  ++v264;
                }
                if ( (unsigned __int64)v264 < v451 && *(unsigned __int16 *)v261 == *(unsigned __int16 *)v264 )
                {
                  v261 += 2;
                  v264 = (_DWORD *)((char *)v264 + 2);
                }
                if ( (unsigned __int64)v264 < v473 && *v261 == *(unsigned __int8 *)v264 )
                  v264 = (_DWORD *)((char *)v264 + 1);
                v270 = (char *)v264 - v260;
              }
              else
              {
                v262 = *(_QWORD *)v261;
                if ( v262 == *(_QWORD *)v260 )
                {
                  v263 = 0;
                  v264 = v22 + 13;
                  v261 = (unsigned __int8 *)v264 - (unsigned int)v28;
                  v265 = v473 - 32;
                  do
                  {
                    if ( (unsigned __int64)v264 >= v241 )
                      goto LABEL_414;
                    v267 = *(_QWORD *)v261;
                    v261 += 8;
                    v266 = v267;
                    v269 = *(_QWORD *)v264;
                    v264 += 2;
                    v268 = v269;
                    v263 += 8;
                  }
                  while ( v266 == v269 );
                  v270 = v263 + (__clz(__rbit64(v268 ^ v266)) >> 3);
                }
                else
                {
                  v270 = __clz(__rbit64(*(_QWORD *)v260 ^ v262)) >> 3;
                  v265 = v473 - 32;
                }
              }
              v291 = v251 - v5;
              v292 = *(_OWORD **)(v6 + 24);
              if ( (unsigned __int64)v251 > v265 )
              {
                v293 = v270;
                sub_1004DD840(v292, v5, v251);
                v291 = v251 - v5;
                v270 = v293;
                v19 = v471;
                v6 = a2;
                goto LABEL_449;
              }
              *v292 = *(_OWORD *)v5;
              v295 = *(_QWORD *)(v6 + 24);
              if ( (unsigned __int64)v291 <= 0x10 )
              {
                *(_QWORD *)(v6 + 24) = v295 + v291;
                v294 = *(_QWORD *)(v6 + 8);
              }
              else
              {
                *(_OWORD *)(v295 + 16) = *((_OWORD *)v5 + 1);
                if ( v291 >= 33 )
                {
                  v296 = v295 + v291;
                  v297 = (_OWORD *)(v295 + 32);
                  v298 = (__int128 *)(v5 + 48);
                  do
                  {
                    *v297 = *(v298 - 1);
                    v299 = *v298;
                    v298 += 2;
                    v297[1] = v299;
                    v297 += 2;
                  }
                  while ( (unsigned __int64)v297 < v296 );
                }
LABEL_449:
                *(_QWORD *)(v6 + 24) += v291;
                v294 = *(_QWORD *)(v6 + 8);
                if ( (unsigned __int64)v291 >= 0x10000 )
                {
                  v343 = (unsigned __int64)(v294 - *(_QWORD *)v6) >> 3;
                  *(_DWORD *)(v6 + 72) = 1;
                  *(_DWORD *)(v6 + 76) = v343;
                }
                v265 = v473 - 32;
              }
              v300 = v270 + 4;
              *(_WORD *)(v294 + 4) = v291;
              *(_DWORD *)v294 = 1;
              v301 = v270 + 1;
              v302 = v28;
              if ( !((v270 + 1) >> 16) )
                goto LABEL_516;
LABEL_459:
              v303 = (unsigned __int64)(v294 - *(_QWORD *)v6) >> 3;
              *(_DWORD *)(v6 + 72) = 2;
              *(_DWORD *)(v6 + 76) = v303;
              v28 = v302;
              goto LABEL_516;
            }
          }
          v244 = (0xCF1BBCDCB7A56463LL * *_X8) >> v465;
          v252 = (unsigned int)v245 >= v462 ? v246 : &v474;
          if ( *v252 == v243 && v252 == v246 )
            break;
          v254 = (unsigned __int64 *)(v12 + v249);
          v245 = *(unsigned int *)(v8 + 4 * v244);
          v246 = (unsigned __int64 *)(v12 + v245);
          if ( (unsigned int)v249 >= v462 )
            v255 = (unsigned __int64 *)(v12 + v249);
          else
            v255 = &v474;
          if ( *(_DWORD *)v255 == *(_DWORD *)v22 && v255 == v254 )
          {
            v281 = (char *)(v22 + 4);
            v282 = (_DWORD *)v254 + 1;
            if ( v241 <= (unsigned __int64)(v22 + 4) )
            {
              v285 = v22 + 4;
              v283 = v453;
LABEL_436:
              if ( (unsigned __int64)v285 < v460 && *v282 == *v285 )
              {
                ++v282;
                ++v285;
              }
              if ( (unsigned __int64)v285 < v451 && *(unsigned __int16 *)v282 == *(unsigned __int16 *)v285 )
              {
                v282 = (_DWORD *)((char *)v282 + 2);
                v285 = (_DWORD *)((char *)v285 + 2);
              }
              if ( (unsigned __int64)v285 < v473 && *(unsigned __int8 *)v282 == *(unsigned __int8 *)v285 )
                v285 = (_DWORD *)((char *)v285 + 1);
              v290 = (char *)v285 - v281;
            }
            else
            {
              v283 = v453;
              if ( *(_QWORD *)v282 == *(_QWORD *)v281 )
              {
                v284 = 0;
                v282 = (_DWORD *)(v12 + 12 + v249);
                v285 = v22 + 12;
                do
                {
                  if ( (unsigned __int64)v285 >= v241 )
                    goto LABEL_436;
                  v287 = *(_QWORD *)v282;
                  v282 += 2;
                  v286 = v287;
                  v289 = *(_QWORD *)v285;
                  v285 += 2;
                  v288 = v289;
                  v284 += 8;
                }
                while ( v286 == v289 );
                v290 = v284 + (__clz(__rbit64(v288 ^ v286)) >> 3);
              }
              else
              {
                v290 = __clz(__rbit64(*(_QWORD *)v281 ^ *(_QWORD *)v282)) >> 3;
              }
            }
            v300 = v290 + 4;
            v302 = v22 - (unsigned __int8 *)v254;
            if ( (unsigned int)v245 > v462 && *v246 == *_X8 )
            {
              v307 = (char *)(_X8 + 1);
              v308 = v246 + 1;
              if ( v241 <= (unsigned __int64)(_X8 + 1) )
              {
                v311 = _X8 + 1;
LABEL_480:
                if ( (unsigned __int64)v311 < v460 && *v308 == *v311 )
                {
                  ++v308;
                  ++v311;
                }
                if ( (unsigned __int64)v311 < v451 && *(unsigned __int16 *)v308 == *(unsigned __int16 *)v311 )
                {
                  v308 = (_DWORD *)((char *)v308 + 2);
                  v311 = (_DWORD *)((char *)v311 + 2);
                }
                if ( (unsigned __int64)v311 < v473 && *(unsigned __int8 *)v308 == *(unsigned __int8 *)v311 )
                  v311 = (_DWORD *)((char *)v311 + 1);
                v265 = v473 - 32;
                v316 = (char *)v311 - v307;
              }
              else
              {
                v309 = *(_QWORD *)v308;
                if ( v309 == *(_QWORD *)v307 )
                {
                  v310 = 0;
                  v308 = (_DWORD *)(v12 + 16 + v245);
                  v311 = _X8 + 2;
                  do
                  {
                    if ( (unsigned __int64)v311 >= v241 )
                      goto LABEL_480;
                    v313 = *(_QWORD *)v308;
                    v308 += 2;
                    v312 = v313;
                    v315 = *(_QWORD *)v311;
                    v311 += 2;
                    v314 = v315;
                    v310 += 8;
                  }
                  while ( v312 == v315 );
                  v316 = v310 + (__clz(__rbit64(v314 ^ v312)) >> 3);
                }
                else
                {
                  v316 = __clz(__rbit64(*(_QWORD *)v307 ^ v309)) >> 3;
                }
                v265 = v473 - 32;
              }
              v317 = v316 + 8;
              if ( v317 > v300 )
              {
                v254 = v246;
                v22 = (unsigned __int8 *)_X8;
                v302 = (char *)_X8 - (char *)v246;
                v300 = v317;
              }
            }
            else
            {
              v265 = v473 - 32;
            }
            if ( (unsigned __int64)v254 > v283 && v22 > v5 )
            {
              v306 = v22 - 1;
              v318 = (unsigned __int8 *)v254 - 1;
              while ( *v306 == *v318 )
              {
                ++v300;
                v304 = v306 - 1;
                if ( v306 > v5 )
                {
                  --v306;
                  v346 = (unsigned __int64)v318-- > v283;
                  if ( v346 )
                    continue;
                }
                goto LABEL_500;
              }
LABEL_468:
              v251 = v306 + 1;
              goto LABEL_502;
            }
LABEL_501:
            v251 = v22;
            goto LABEL_502;
          }
          if ( (unsigned __int64)_X8 >= v242 )
          {
            __asm
            {
              PRFM            #0, [X8,#0x40]
              PRFM            #0, [X8,#0x80]
            }
            ++v247;
            v242 += 256LL;
          }
          __asm { PRFM            #0, [X8,#0x100] }
          v22 = (unsigned __int8 *)_X8;
          v243 = *_X8;
          _X8 = (_QWORD *)((char *)_X8 + v247);
          if ( (unsigned __int64)_X8 > v19 )
            goto LABEL_550;
        }
        v271 = (char *)(v22 + 8);
        v272 = v246 + 1;
        if ( v241 <= (unsigned __int64)(v22 + 8) )
        {
          v275 = v22 + 8;
          v273 = v453;
LABEL_425:
          if ( (unsigned __int64)v275 < v460 && *v272 == *v275 )
          {
            ++v272;
            ++v275;
          }
          if ( (unsigned __int64)v275 < v451 && *(unsigned __int16 *)v272 == *(unsigned __int16 *)v275 )
          {
            v272 = (_DWORD *)((char *)v272 + 2);
            v275 = (_DWORD *)((char *)v275 + 2);
          }
          if ( (unsigned __int64)v275 < v473 && *(unsigned __int8 *)v272 == *(unsigned __int8 *)v275 )
            v275 = (_DWORD *)((char *)v275 + 1);
          v265 = v473 - 32;
          v280 = (char *)v275 - v271;
        }
        else
        {
          v273 = v453;
          if ( *(_QWORD *)v272 == *(_QWORD *)v271 )
          {
            v274 = 0;
            v272 = v246 + 2;
            v275 = v22 + 16;
            do
            {
              if ( (unsigned __int64)v275 >= v241 )
                goto LABEL_425;
              v277 = *(_QWORD *)v272;
              v272 += 2;
              v276 = v277;
              v279 = *(_QWORD *)v275;
              v275 += 2;
              v278 = v279;
              v274 += 8;
            }
            while ( v276 == v279 );
            v280 = v274 + (__clz(__rbit64(v278 ^ v276)) >> 3);
          }
          else
          {
            v280 = __clz(__rbit64(*(_QWORD *)v271 ^ *(_QWORD *)v272)) >> 3;
          }
          v265 = v473 - 32;
        }
        v300 = v280 + 8;
        v302 = v22 - (unsigned __int8 *)v246;
        if ( (unsigned __int64)v246 <= v273 || v22 <= v5 )
          goto LABEL_501;
        v304 = v22 - 1;
        v305 = (unsigned __int8 *)v246 - 1;
        while ( *v304 == *v305 )
        {
          ++v300;
          v306 = v304 - 1;
          if ( v304 > v5 )
          {
            --v304;
            v346 = (unsigned __int64)v305-- > v273;
            if ( v346 )
              continue;
          }
          goto LABEL_468;
        }
LABEL_500:
        v251 = v304 + 1;
LABEL_502:
        if ( v247 <= 3 )
          *(_DWORD *)(v8 + 4 * v244) = (_DWORD)_X8 - v12;
        v319 = v251 - v5;
        v320 = *(_OWORD **)(v6 + 24);
        if ( (unsigned __int64)v251 > v265 )
        {
          v321 = v5;
          v322 = v302;
          sub_1004DD840(v320, v321, v251);
          v302 = v322;
          v19 = v471;
          v6 = a2;
          goto LABEL_506;
        }
        *v320 = *(_OWORD *)v5;
        v323 = *(_QWORD *)(v6 + 24);
        if ( (unsigned __int64)v319 <= 0x10 )
        {
          *(_QWORD *)(v6 + 24) = v323 + v319;
          v294 = *(_QWORD *)(v6 + 8);
        }
        else
        {
          *(_OWORD *)(v323 + 16) = *((_OWORD *)v5 + 1);
          if ( v319 >= 33 )
          {
            v324 = v323 + v319;
            v325 = (_OWORD *)(v323 + 32);
            v326 = (__int128 *)(v5 + 48);
            do
            {
              *v325 = *(v326 - 1);
              v327 = *v326;
              v326 += 2;
              v325[1] = v327;
              v325 += 2;
            }
            while ( (unsigned __int64)v325 < v324 );
          }
LABEL_506:
          *(_QWORD *)(v6 + 24) += v319;
          v294 = *(_QWORD *)(v6 + 8);
          if ( (unsigned __int64)v319 >= 0x10000 )
          {
            v342 = (unsigned __int64)(v294 - *(_QWORD *)v6) >> 3;
            *(_DWORD *)(v6 + 72) = 1;
            *(_DWORD *)(v6 + 76) = v342;
          }
          v265 = v473 - 32;
        }
        *(_WORD *)(v294 + 4) = v319;
        *(_DWORD *)v294 = v302 + 3;
        v301 = v300 - 3;
        v27 = v28;
        v28 = v302;
        if ( v300 - 3 >= 0x10000 )
          goto LABEL_459;
LABEL_516:
        *(_WORD *)(v294 + 6) = v301;
        *(_QWORD *)(v6 + 8) = v294 + 8;
        v5 = &v251[v300];
        if ( (unsigned __int64)&v251[v300] <= v19 )
        {
          v328 = *(_QWORD *)(v12 + (unsigned int)(v250 + 2));
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * v328) >> v465)) = v250 + 2;
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v465)) = (_DWORD)v5 - 2 - v12;
          *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBB000000LL * v328) >> v469)) = v250 + 2;
          *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)(v5 - 1)) >> v469)) = (_DWORD)v5 - 1 - v12;
          while ( 1 )
          {
            v121 = v27;
            v27 = v28;
            if ( !(_DWORD)v121 || *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v121] )
              break;
            v329 = (char *)(v5 + 4);
            v330 = &v5[-(unsigned int)v121 + 4];
            if ( v241 <= (unsigned __int64)(v5 + 4) )
            {
              v332 = v5 + 4;
LABEL_528:
              if ( (unsigned __int64)v332 < v460 && *(_DWORD *)v330 == *v332 )
              {
                v330 += 4;
                ++v332;
              }
              if ( (unsigned __int64)v332 < v451 && *(unsigned __int16 *)v330 == *(unsigned __int16 *)v332 )
              {
                v330 += 2;
                v332 = (_DWORD *)((char *)v332 + 2);
              }
              if ( (unsigned __int64)v332 < v473 && *v330 == *(unsigned __int8 *)v332 )
                v332 = (_DWORD *)((char *)v332 + 1);
              v337 = (char *)v332 - v329;
            }
            else if ( *(_QWORD *)v330 == *(_QWORD *)v329 )
            {
              v331 = 0;
              v332 = v5 + 12;
              v330 = &v5[-(unsigned int)v121 + 12];
              do
              {
                if ( (unsigned __int64)v332 >= v241 )
                  goto LABEL_528;
                v334 = *(_QWORD *)v330;
                v330 += 8;
                v333 = v334;
                v336 = *(_QWORD *)v332;
                v332 += 2;
                v335 = v336;
                v331 += 8;
              }
              while ( v333 == v336 );
              v337 = v331 + (__clz(__rbit64(v335 ^ v333)) >> 3);
            }
            else
            {
              v337 = __clz(__rbit64(*(_QWORD *)v329 ^ *(_QWORD *)v330)) >> 3;
            }
            v338 = *(_QWORD *)v5;
            *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)v5) >> v469)) = (_DWORD)v5 - v12;
            *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * v338) >> v465)) = (_DWORD)v5 - v12;
            v339 = *(_OWORD **)(v6 + 24);
            if ( (unsigned __int64)v5 <= v265 )
            {
              *v339 = *(_OWORD *)v5;
            }
            else
            {
              sub_1004DD840(v339, v5, v5);
              v265 = v473 - 32;
              v19 = v471;
              v6 = a2;
            }
            v340 = *(_QWORD *)(v6 + 8);
            *(_WORD *)(v340 + 4) = 0;
            *(_DWORD *)v340 = 1;
            if ( v337 + 1 >= 0x10000 )
            {
              v341 = (unsigned __int64)(v340 - *(_QWORD *)v6) >> 3;
              *(_DWORD *)(v6 + 72) = 2;
              *(_DWORD *)(v6 + 76) = v341;
            }
            *(_WORD *)(v340 + 6) = v337 + 1;
            *(_QWORD *)(v6 + 8) = v340 + 8;
            v5 += v337 + 4;
            v28 = v121;
            v120 = v27;
            if ( (unsigned __int64)v5 > v19 )
              goto LABEL_547;
          }
          v120 = v121;
          v121 = v28;
        }
        else
        {
          v120 = v27;
          v121 = v28;
        }
LABEL_547:
        _X8 = v5 + 1;
        v28 = v121;
        v27 = v120;
        v22 = v5;
        if ( (unsigned __int64)(v5 + 1) > v19 )
          goto LABEL_551;
      }
    }
LABEL_550:
    LODWORD(v120) = v27;
    LODWORD(v121) = v28;
    goto LABEL_551;
  }
  if ( v7 == 6 )
  {
    v475 = -19230;
    v474 = 0xF0DEBC9A78563412LL;
    if ( (unsigned __int64)_X8 <= v19 )
    {
      v464 = 64 - v9;
      v468 = 64 - v11;
      v138 = v473 - 7;
      v450 = v473 - 1;
      v459 = v473 - 3;
      while ( 1 )
      {
        v139 = (unsigned __int64)(v22 + 256);
        v140 = *(_QWORD *)v22;
        v141 = (0xCF1BBCDCB7A56463LL * *(_QWORD *)v22) >> v464;
        v142 = *(unsigned int *)(v8 + 4 * v141);
        v143 = (unsigned __int64 *)(v12 + v142);
        v144 = 1;
        while ( 1 )
        {
          v145 = (0xCF1BBCDCBF9B0000LL * v140) >> v468;
          v146 = *(unsigned int *)(v10 + 4 * v145);
          v147 = (_DWORD)v22 - v12;
          *(_DWORD *)(v10 + 4 * v145) = (_DWORD)v22 - v12;
          *(_DWORD *)(v8 + 4 * v141) = (_DWORD)v22 - v12;
          if ( (_DWORD)v28 )
          {
            v148 = v22 + 1;
            if ( *(_DWORD *)&v22[-(unsigned int)v28 + 1] == *(_DWORD *)(v22 + 1) )
            {
              v157 = (char *)(v22 + 5);
              v158 = &v22[-(unsigned int)v28 + 5];
              if ( v138 <= (unsigned __int64)(v22 + 5) )
              {
                v161 = v22 + 5;
                v162 = v473 - 32;
LABEL_237:
                if ( (unsigned __int64)v161 < v459 && *(_DWORD *)v158 == *v161 )
                {
                  v158 += 4;
                  ++v161;
                }
                if ( (unsigned __int64)v161 < v450 && *(unsigned __int16 *)v158 == *(unsigned __int16 *)v161 )
                {
                  v158 += 2;
                  v161 = (_DWORD *)((char *)v161 + 2);
                }
                if ( (unsigned __int64)v161 < v473 && *v158 == *(unsigned __int8 *)v161 )
                  v161 = (_DWORD *)((char *)v161 + 1);
                v167 = (char *)v161 - v157;
              }
              else
              {
                v159 = *(_QWORD *)v158;
                if ( v159 == *(_QWORD *)v157 )
                {
                  v160 = 0;
                  v161 = v22 + 13;
                  v158 = (unsigned __int8 *)v161 - (unsigned int)v28;
                  v162 = v473 - 32;
                  do
                  {
                    if ( (unsigned __int64)v161 >= v138 )
                      goto LABEL_237;
                    v164 = *(_QWORD *)v158;
                    v158 += 8;
                    v163 = v164;
                    v166 = *(_QWORD *)v161;
                    v161 += 2;
                    v165 = v166;
                    v160 += 8;
                  }
                  while ( v163 == v166 );
                  v167 = v160 + (__clz(__rbit64(v165 ^ v163)) >> 3);
                }
                else
                {
                  v167 = __clz(__rbit64(*(_QWORD *)v157 ^ v159)) >> 3;
                  v162 = v473 - 32;
                }
              }
              v188 = v148 - v5;
              v189 = *(_OWORD **)(v6 + 24);
              if ( (unsigned __int64)v148 > v162 )
              {
                v190 = v167;
                sub_1004DD840(v189, v5, v148);
                v188 = v148 - v5;
                v167 = v190;
                v19 = v471;
                v6 = a2;
                goto LABEL_272;
              }
              *v189 = *(_OWORD *)v5;
              v192 = *(_QWORD *)(v6 + 24);
              if ( (unsigned __int64)v188 <= 0x10 )
              {
                *(_QWORD *)(v6 + 24) = v192 + v188;
                v191 = *(_QWORD *)(v6 + 8);
              }
              else
              {
                *(_OWORD *)(v192 + 16) = *((_OWORD *)v5 + 1);
                if ( v188 >= 33 )
                {
                  v193 = v192 + v188;
                  v194 = (_OWORD *)(v192 + 32);
                  v195 = (__int128 *)(v5 + 48);
                  do
                  {
                    *v194 = *(v195 - 1);
                    v196 = *v195;
                    v195 += 2;
                    v194[1] = v196;
                    v194 += 2;
                  }
                  while ( (unsigned __int64)v194 < v193 );
                }
LABEL_272:
                *(_QWORD *)(v6 + 24) += v188;
                v191 = *(_QWORD *)(v6 + 8);
                if ( (unsigned __int64)v188 >= 0x10000 )
                {
                  v240 = (unsigned __int64)(v191 - *(_QWORD *)v6) >> 3;
                  *(_DWORD *)(v6 + 72) = 1;
                  *(_DWORD *)(v6 + 76) = v240;
                }
                v162 = v473 - 32;
              }
              v197 = v167 + 4;
              *(_WORD *)(v191 + 4) = v188;
              *(_DWORD *)v191 = 1;
              v198 = v167 + 1;
              v199 = v28;
              if ( !((v167 + 1) >> 16) )
                goto LABEL_339;
LABEL_282:
              v200 = (unsigned __int64)(v191 - *(_QWORD *)v6) >> 3;
              *(_DWORD *)(v6 + 72) = 2;
              *(_DWORD *)(v6 + 76) = v200;
              v28 = v199;
              goto LABEL_339;
            }
          }
          v141 = (0xCF1BBCDCB7A56463LL * *_X8) >> v464;
          v149 = (unsigned int)v142 >= v462 ? v143 : &v474;
          if ( *v149 == v140 && v149 == v143 )
            break;
          v151 = (unsigned __int64 *)(v12 + v146);
          v142 = *(unsigned int *)(v8 + 4 * v141);
          v143 = (unsigned __int64 *)(v12 + v142);
          if ( (unsigned int)v146 >= v462 )
            v152 = (unsigned __int64 *)(v12 + v146);
          else
            v152 = &v474;
          if ( *(_DWORD *)v152 == *(_DWORD *)v22 && v152 == v151 )
          {
            v178 = (char *)(v22 + 4);
            v179 = (_DWORD *)v151 + 1;
            if ( v138 <= (unsigned __int64)(v22 + 4) )
            {
              v182 = v22 + 4;
              v180 = v453;
LABEL_259:
              if ( (unsigned __int64)v182 < v459 && *v179 == *v182 )
              {
                ++v179;
                ++v182;
              }
              if ( (unsigned __int64)v182 < v450 && *(unsigned __int16 *)v179 == *(unsigned __int16 *)v182 )
              {
                v179 = (_DWORD *)((char *)v179 + 2);
                v182 = (_DWORD *)((char *)v182 + 2);
              }
              if ( (unsigned __int64)v182 < v473 && *(unsigned __int8 *)v179 == *(unsigned __int8 *)v182 )
                v182 = (_DWORD *)((char *)v182 + 1);
              v187 = (char *)v182 - v178;
            }
            else
            {
              v180 = v453;
              if ( *(_QWORD *)v179 == *(_QWORD *)v178 )
              {
                v181 = 0;
                v179 = (_DWORD *)(v12 + 12 + v146);
                v182 = v22 + 12;
                do
                {
                  if ( (unsigned __int64)v182 >= v138 )
                    goto LABEL_259;
                  v184 = *(_QWORD *)v179;
                  v179 += 2;
                  v183 = v184;
                  v186 = *(_QWORD *)v182;
                  v182 += 2;
                  v185 = v186;
                  v181 += 8;
                }
                while ( v183 == v186 );
                v187 = v181 + (__clz(__rbit64(v185 ^ v183)) >> 3);
              }
              else
              {
                v187 = __clz(__rbit64(*(_QWORD *)v178 ^ *(_QWORD *)v179)) >> 3;
              }
            }
            v197 = v187 + 4;
            v199 = v22 - (unsigned __int8 *)v151;
            if ( (unsigned int)v142 > v462 && *v143 == *_X8 )
            {
              v204 = (char *)(_X8 + 1);
              v205 = v143 + 1;
              if ( v138 <= (unsigned __int64)(_X8 + 1) )
              {
                v208 = _X8 + 1;
LABEL_303:
                if ( (unsigned __int64)v208 < v459 && *v205 == *v208 )
                {
                  ++v205;
                  ++v208;
                }
                if ( (unsigned __int64)v208 < v450 && *(unsigned __int16 *)v205 == *(unsigned __int16 *)v208 )
                {
                  v205 = (_DWORD *)((char *)v205 + 2);
                  v208 = (_DWORD *)((char *)v208 + 2);
                }
                if ( (unsigned __int64)v208 < v473 && *(unsigned __int8 *)v205 == *(unsigned __int8 *)v208 )
                  v208 = (_DWORD *)((char *)v208 + 1);
                v162 = v473 - 32;
                v213 = (char *)v208 - v204;
              }
              else
              {
                v206 = *(_QWORD *)v205;
                if ( v206 == *(_QWORD *)v204 )
                {
                  v207 = 0;
                  v205 = (_DWORD *)(v12 + 16 + v142);
                  v208 = _X8 + 2;
                  do
                  {
                    if ( (unsigned __int64)v208 >= v138 )
                      goto LABEL_303;
                    v210 = *(_QWORD *)v205;
                    v205 += 2;
                    v209 = v210;
                    v212 = *(_QWORD *)v208;
                    v208 += 2;
                    v211 = v212;
                    v207 += 8;
                  }
                  while ( v209 == v212 );
                  v213 = v207 + (__clz(__rbit64(v211 ^ v209)) >> 3);
                }
                else
                {
                  v213 = __clz(__rbit64(*(_QWORD *)v204 ^ v206)) >> 3;
                }
                v162 = v473 - 32;
              }
              v214 = v213 + 8;
              if ( v214 > v197 )
              {
                v151 = v143;
                v22 = (unsigned __int8 *)_X8;
                v199 = (char *)_X8 - (char *)v143;
                v197 = v214;
              }
            }
            else
            {
              v162 = v473 - 32;
            }
            if ( (unsigned __int64)v151 > v180 && v22 > v5 )
            {
              v203 = v22 - 1;
              v215 = (unsigned __int8 *)v151 - 1;
              while ( *v203 == *v215 )
              {
                ++v197;
                v201 = v203 - 1;
                if ( v203 > v5 )
                {
                  --v203;
                  v346 = (unsigned __int64)v215-- > v180;
                  if ( v346 )
                    continue;
                }
                goto LABEL_323;
              }
LABEL_291:
              v148 = v203 + 1;
              goto LABEL_325;
            }
LABEL_324:
            v148 = v22;
            goto LABEL_325;
          }
          if ( (unsigned __int64)_X8 >= v139 )
          {
            __asm
            {
              PRFM            #0, [X8,#0x40]
              PRFM            #0, [X8,#0x80]
            }
            ++v144;
            v139 += 256LL;
          }
          __asm { PRFM            #0, [X8,#0x100] }
          v22 = (unsigned __int8 *)_X8;
          v140 = *_X8;
          _X8 = (_QWORD *)((char *)_X8 + v144);
          if ( (unsigned __int64)_X8 > v19 )
            goto LABEL_550;
        }
        v168 = (char *)(v22 + 8);
        v169 = v143 + 1;
        if ( v138 <= (unsigned __int64)(v22 + 8) )
        {
          v172 = v22 + 8;
          v170 = v453;
LABEL_248:
          if ( (unsigned __int64)v172 < v459 && *v169 == *v172 )
          {
            ++v169;
            ++v172;
          }
          if ( (unsigned __int64)v172 < v450 && *(unsigned __int16 *)v169 == *(unsigned __int16 *)v172 )
          {
            v169 = (_DWORD *)((char *)v169 + 2);
            v172 = (_DWORD *)((char *)v172 + 2);
          }
          if ( (unsigned __int64)v172 < v473 && *(unsigned __int8 *)v169 == *(unsigned __int8 *)v172 )
            v172 = (_DWORD *)((char *)v172 + 1);
          v162 = v473 - 32;
          v177 = (char *)v172 - v168;
        }
        else
        {
          v170 = v453;
          if ( *(_QWORD *)v169 == *(_QWORD *)v168 )
          {
            v171 = 0;
            v169 = v143 + 2;
            v172 = v22 + 16;
            do
            {
              if ( (unsigned __int64)v172 >= v138 )
                goto LABEL_248;
              v174 = *(_QWORD *)v169;
              v169 += 2;
              v173 = v174;
              v176 = *(_QWORD *)v172;
              v172 += 2;
              v175 = v176;
              v171 += 8;
            }
            while ( v173 == v176 );
            v177 = v171 + (__clz(__rbit64(v175 ^ v173)) >> 3);
          }
          else
          {
            v177 = __clz(__rbit64(*(_QWORD *)v168 ^ *(_QWORD *)v169)) >> 3;
          }
          v162 = v473 - 32;
        }
        v197 = v177 + 8;
        v199 = v22 - (unsigned __int8 *)v143;
        if ( (unsigned __int64)v143 <= v170 || v22 <= v5 )
          goto LABEL_324;
        v201 = v22 - 1;
        v202 = (unsigned __int8 *)v143 - 1;
        while ( *v201 == *v202 )
        {
          ++v197;
          v203 = v201 - 1;
          if ( v201 > v5 )
          {
            --v201;
            v346 = (unsigned __int64)v202-- > v170;
            if ( v346 )
              continue;
          }
          goto LABEL_291;
        }
LABEL_323:
        v148 = v201 + 1;
LABEL_325:
        if ( v144 <= 3 )
          *(_DWORD *)(v8 + 4 * v141) = (_DWORD)_X8 - v12;
        v216 = v148 - v5;
        v217 = *(_OWORD **)(v6 + 24);
        if ( (unsigned __int64)v148 > v162 )
        {
          v218 = v5;
          v219 = v199;
          sub_1004DD840(v217, v218, v148);
          v199 = v219;
          v19 = v471;
          v6 = a2;
          goto LABEL_329;
        }
        *v217 = *(_OWORD *)v5;
        v220 = *(_QWORD *)(v6 + 24);
        if ( (unsigned __int64)v216 <= 0x10 )
        {
          *(_QWORD *)(v6 + 24) = v220 + v216;
          v191 = *(_QWORD *)(v6 + 8);
        }
        else
        {
          *(_OWORD *)(v220 + 16) = *((_OWORD *)v5 + 1);
          if ( v216 >= 33 )
          {
            v221 = v220 + v216;
            v222 = (_OWORD *)(v220 + 32);
            v223 = (__int128 *)(v5 + 48);
            do
            {
              *v222 = *(v223 - 1);
              v224 = *v223;
              v223 += 2;
              v222[1] = v224;
              v222 += 2;
            }
            while ( (unsigned __int64)v222 < v221 );
          }
LABEL_329:
          *(_QWORD *)(v6 + 24) += v216;
          v191 = *(_QWORD *)(v6 + 8);
          if ( (unsigned __int64)v216 >= 0x10000 )
          {
            v239 = (unsigned __int64)(v191 - *(_QWORD *)v6) >> 3;
            *(_DWORD *)(v6 + 72) = 1;
            *(_DWORD *)(v6 + 76) = v239;
          }
          v162 = v473 - 32;
        }
        *(_WORD *)(v191 + 4) = v216;
        *(_DWORD *)v191 = v199 + 3;
        v198 = v197 - 3;
        v27 = v28;
        v28 = v199;
        if ( v197 - 3 >= 0x10000 )
          goto LABEL_282;
LABEL_339:
        *(_WORD *)(v191 + 6) = v198;
        *(_QWORD *)(v6 + 8) = v191 + 8;
        v5 = &v148[v197];
        if ( (unsigned __int64)&v148[v197] <= v19 )
        {
          v225 = *(_QWORD *)(v12 + (unsigned int)(v147 + 2));
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * v225) >> v464)) = v147 + 2;
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v464)) = (_DWORD)v5 - 2 - v12;
          *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBF9B0000LL * v225) >> v468)) = v147 + 2;
          *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v5 - 1)) >> v468)) = (_DWORD)v5 - 1 - v12;
          while ( 1 )
          {
            v121 = v27;
            v27 = v28;
            if ( !(_DWORD)v121 || *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v121] )
              break;
            v226 = (char *)(v5 + 4);
            v227 = &v5[-(unsigned int)v121 + 4];
            if ( v138 <= (unsigned __int64)(v5 + 4) )
            {
              v229 = v5 + 4;
LABEL_351:
              if ( (unsigned __int64)v229 < v459 && *(_DWORD *)v227 == *v229 )
              {
                v227 += 4;
                ++v229;
              }
              if ( (unsigned __int64)v229 < v450 && *(unsigned __int16 *)v227 == *(unsigned __int16 *)v229 )
              {
                v227 += 2;
                v229 = (_DWORD *)((char *)v229 + 2);
              }
              if ( (unsigned __int64)v229 < v473 && *v227 == *(unsigned __int8 *)v229 )
                v229 = (_DWORD *)((char *)v229 + 1);
              v234 = (char *)v229 - v226;
            }
            else if ( *(_QWORD *)v227 == *(_QWORD *)v226 )
            {
              v228 = 0;
              v229 = v5 + 12;
              v227 = &v5[-(unsigned int)v121 + 12];
              do
              {
                if ( (unsigned __int64)v229 >= v138 )
                  goto LABEL_351;
                v231 = *(_QWORD *)v227;
                v227 += 8;
                v230 = v231;
                v233 = *(_QWORD *)v229;
                v229 += 2;
                v232 = v233;
                v228 += 8;
              }
              while ( v230 == v233 );
              v234 = v228 + (__clz(__rbit64(v232 ^ v230)) >> 3);
            }
            else
            {
              v234 = __clz(__rbit64(*(_QWORD *)v226 ^ *(_QWORD *)v227)) >> 3;
            }
            v235 = *(_QWORD *)v5;
            *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)v5) >> v468)) = (_DWORD)v5 - v12;
            *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * v235) >> v464)) = (_DWORD)v5 - v12;
            v236 = *(_OWORD **)(v6 + 24);
            if ( (unsigned __int64)v5 <= v162 )
            {
              *v236 = *(_OWORD *)v5;
            }
            else
            {
              sub_1004DD840(v236, v5, v5);
              v162 = v473 - 32;
              v19 = v471;
              v6 = a2;
            }
            v237 = *(_QWORD *)(v6 + 8);
            *(_WORD *)(v237 + 4) = 0;
            *(_DWORD *)v237 = 1;
            if ( v234 + 1 >= 0x10000 )
            {
              v238 = (unsigned __int64)(v237 - *(_QWORD *)v6) >> 3;
              *(_DWORD *)(v6 + 72) = 2;
              *(_DWORD *)(v6 + 76) = v238;
            }
            *(_WORD *)(v237 + 6) = v234 + 1;
            *(_QWORD *)(v6 + 8) = v237 + 8;
            v5 += v234 + 4;
            v28 = v121;
            v120 = v27;
            if ( (unsigned __int64)v5 > v19 )
              goto LABEL_370;
          }
          v120 = v121;
          v121 = v28;
        }
        else
        {
          v120 = v27;
          v121 = v28;
        }
LABEL_370:
        _X8 = v5 + 1;
        v28 = v121;
        v27 = v120;
        v22 = v5;
        if ( (unsigned __int64)(v5 + 1) > v19 )
          goto LABEL_551;
      }
    }
    goto LABEL_550;
  }
  if ( v7 != 7 )
  {
    v475 = -19230;
    v474 = 0xF0DEBC9A78563412LL;
    if ( (unsigned __int64)_X8 <= v19 )
    {
      v466 = 64 - v9;
      v470 = 32 - v11;
      v348 = v473 - 7;
      v452 = v473 - 1;
      v461 = v473 - 3;
      while ( 1 )
      {
        v349 = (unsigned __int64)(v22 + 256);
        v350 = *(_QWORD *)v22;
        v351 = (0xCF1BBCDCB7A56463LL * *(_QWORD *)v22) >> v466;
        v352 = *(unsigned int *)(v8 + 4 * v351);
        v353 = (unsigned __int64 *)(v12 + v352);
        v354 = 1;
        while ( 1 )
        {
          v355 = (unsigned int)(-1640531535 * v350) >> v470;
          v356 = *(unsigned int *)(v10 + 4LL * v355);
          v357 = (_DWORD)v22 - v12;
          *(_DWORD *)(v10 + 4LL * v355) = (_DWORD)v22 - v12;
          *(_DWORD *)(v8 + 4 * v351) = (_DWORD)v22 - v12;
          if ( (_DWORD)v28 )
          {
            v358 = v22 + 1;
            if ( *(_DWORD *)&v22[-(unsigned int)v28 + 1] == *(_DWORD *)(v22 + 1) )
            {
              v367 = (char *)(v22 + 5);
              v368 = &v22[-(unsigned int)v28 + 5];
              if ( v348 <= (unsigned __int64)(v22 + 5) )
              {
                v371 = v22 + 5;
                v372 = v473 - 32;
LABEL_604:
                if ( (unsigned __int64)v371 < v461 && *(_DWORD *)v368 == *v371 )
                {
                  v368 += 4;
                  ++v371;
                }
                if ( (unsigned __int64)v371 < v452 && *(unsigned __int16 *)v368 == *(unsigned __int16 *)v371 )
                {
                  v368 += 2;
                  v371 = (_DWORD *)((char *)v371 + 2);
                }
                if ( (unsigned __int64)v371 < v473 && *v368 == *(unsigned __int8 *)v371 )
                  v371 = (_DWORD *)((char *)v371 + 1);
                v377 = (char *)v371 - v367;
              }
              else
              {
                v369 = *(_QWORD *)v368;
                if ( v369 == *(_QWORD *)v367 )
                {
                  v370 = 0;
                  v371 = v22 + 13;
                  v368 = (unsigned __int8 *)v371 - (unsigned int)v28;
                  v372 = v473 - 32;
                  do
                  {
                    if ( (unsigned __int64)v371 >= v348 )
                      goto LABEL_604;
                    v374 = *(_QWORD *)v368;
                    v368 += 8;
                    v373 = v374;
                    v376 = *(_QWORD *)v371;
                    v371 += 2;
                    v375 = v376;
                    v370 += 8;
                  }
                  while ( v373 == v376 );
                  v377 = v370 + (__clz(__rbit64(v375 ^ v373)) >> 3);
                }
                else
                {
                  v377 = __clz(__rbit64(*(_QWORD *)v367 ^ v369)) >> 3;
                  v372 = v473 - 32;
                }
              }
              v398 = v358 - v5;
              v399 = *(_OWORD **)(v6 + 24);
              if ( (unsigned __int64)v358 > v372 )
              {
                v400 = v377;
                sub_1004DD840(v399, v5, v358);
                v398 = v358 - v5;
                v377 = v400;
                v19 = v471;
                v6 = a2;
                goto LABEL_639;
              }
              *v399 = *(_OWORD *)v5;
              v402 = *(_QWORD *)(v6 + 24);
              if ( (unsigned __int64)v398 <= 0x10 )
              {
                *(_QWORD *)(v6 + 24) = v402 + v398;
                v401 = *(_QWORD *)(v6 + 8);
              }
              else
              {
                *(_OWORD *)(v402 + 16) = *((_OWORD *)v5 + 1);
                if ( v398 >= 33 )
                {
                  v403 = v402 + v398;
                  v404 = (_OWORD *)(v402 + 32);
                  v405 = (__int128 *)(v5 + 48);
                  do
                  {
                    *v404 = *(v405 - 1);
                    v406 = *v405;
                    v405 += 2;
                    v404[1] = v406;
                    v404 += 2;
                  }
                  while ( (unsigned __int64)v404 < v403 );
                }
LABEL_639:
                *(_QWORD *)(v6 + 24) += v398;
                v401 = *(_QWORD *)(v6 + 8);
                if ( (unsigned __int64)v398 >= 0x10000 )
                {
                  v448 = (unsigned __int64)(v401 - *(_QWORD *)v6) >> 3;
                  *(_DWORD *)(v6 + 72) = 1;
                  *(_DWORD *)(v6 + 76) = v448;
                }
                v372 = v473 - 32;
              }
              v407 = v377 + 4;
              *(_WORD *)(v401 + 4) = v398;
              *(_DWORD *)v401 = 1;
              v408 = v377 + 1;
              v409 = v28;
              if ( !((v377 + 1) >> 16) )
                goto LABEL_706;
LABEL_649:
              v410 = (unsigned __int64)(v401 - *(_QWORD *)v6) >> 3;
              *(_DWORD *)(v6 + 72) = 2;
              *(_DWORD *)(v6 + 76) = v410;
              v28 = v409;
              goto LABEL_706;
            }
          }
          v350 = *_X8;
          v351 = (0xCF1BBCDCB7A56463LL * *_X8) >> v466;
          v359 = &v474;
          v360 = (unsigned int)v352 >= v462 ? v353 : &v474;
          if ( *v360 == *(_QWORD *)v22 && v360 == v353 )
            break;
          v362 = (unsigned __int64 *)(v12 + v356);
          v352 = *(unsigned int *)(v8 + 4 * v351);
          v353 = (unsigned __int64 *)(v12 + v352);
          if ( (unsigned int)v356 >= v462 )
            v359 = (unsigned __int64 *)(v12 + v356);
          if ( *(_DWORD *)v359 == (unsigned int)*(_QWORD *)v22 && v359 == v362 )
          {
            v388 = (char *)(v22 + 4);
            v389 = (_DWORD *)v362 + 1;
            if ( v348 <= (unsigned __int64)(v22 + 4) )
            {
              v392 = v22 + 4;
              v390 = v453;
LABEL_626:
              if ( (unsigned __int64)v392 < v461 && *v389 == *v392 )
              {
                ++v389;
                ++v392;
              }
              if ( (unsigned __int64)v392 < v452 && *(unsigned __int16 *)v389 == *(unsigned __int16 *)v392 )
              {
                v389 = (_DWORD *)((char *)v389 + 2);
                v392 = (_DWORD *)((char *)v392 + 2);
              }
              if ( (unsigned __int64)v392 < v473 && *(unsigned __int8 *)v389 == *(unsigned __int8 *)v392 )
                v392 = (_DWORD *)((char *)v392 + 1);
              v397 = (char *)v392 - v388;
            }
            else
            {
              v390 = v453;
              if ( *(_QWORD *)v389 == *(_QWORD *)v388 )
              {
                v391 = 0;
                v389 = (_DWORD *)(v12 + 12 + v356);
                v392 = v22 + 12;
                do
                {
                  if ( (unsigned __int64)v392 >= v348 )
                    goto LABEL_626;
                  v394 = *(_QWORD *)v389;
                  v389 += 2;
                  v393 = v394;
                  v396 = *(_QWORD *)v392;
                  v392 += 2;
                  v395 = v396;
                  v391 += 8;
                }
                while ( v393 == v396 );
                v397 = v391 + (__clz(__rbit64(v395 ^ v393)) >> 3);
              }
              else
              {
                v397 = __clz(__rbit64(*(_QWORD *)v388 ^ *(_QWORD *)v389)) >> 3;
              }
            }
            v407 = v397 + 4;
            v409 = v22 - (unsigned __int8 *)v362;
            if ( (unsigned int)v352 > v462 && *v353 == v350 )
            {
              v414 = (char *)(_X8 + 1);
              v415 = v353 + 1;
              if ( v348 <= (unsigned __int64)(_X8 + 1) )
              {
                v418 = _X8 + 1;
LABEL_670:
                if ( (unsigned __int64)v418 < v461 && *v415 == *v418 )
                {
                  ++v415;
                  ++v418;
                }
                if ( (unsigned __int64)v418 < v452 && *(unsigned __int16 *)v415 == *(unsigned __int16 *)v418 )
                {
                  v415 = (_DWORD *)((char *)v415 + 2);
                  v418 = (_DWORD *)((char *)v418 + 2);
                }
                if ( (unsigned __int64)v418 < v473 && *(unsigned __int8 *)v415 == *(unsigned __int8 *)v418 )
                  v418 = (_DWORD *)((char *)v418 + 1);
                v372 = v473 - 32;
                v423 = (char *)v418 - v414;
              }
              else
              {
                v416 = *(_QWORD *)v415;
                if ( v416 == *(_QWORD *)v414 )
                {
                  v417 = 0;
                  v415 = (_DWORD *)(v12 + 16 + v352);
                  v418 = _X8 + 2;
                  do
                  {
                    if ( (unsigned __int64)v418 >= v348 )
                      goto LABEL_670;
                    v420 = *(_QWORD *)v415;
                    v415 += 2;
                    v419 = v420;
                    v422 = *(_QWORD *)v418;
                    v418 += 2;
                    v421 = v422;
                    v417 += 8;
                  }
                  while ( v419 == v422 );
                  v423 = v417 + (__clz(__rbit64(v421 ^ v419)) >> 3);
                }
                else
                {
                  v423 = __clz(__rbit64(*(_QWORD *)v414 ^ v416)) >> 3;
                }
                v372 = v473 - 32;
              }
              v424 = v423 + 8;
              if ( v424 > v407 )
              {
                v362 = v353;
                v22 = (unsigned __int8 *)_X8;
                v409 = (char *)_X8 - (char *)v353;
                v407 = v424;
              }
            }
            else
            {
              v372 = v473 - 32;
            }
            if ( (unsigned __int64)v362 > v390 && v22 > v5 )
            {
              v413 = v22 - 1;
              v425 = (unsigned __int8 *)v362 - 1;
              while ( *v413 == *v425 )
              {
                ++v407;
                v411 = v413 - 1;
                if ( v413 > v5 )
                {
                  --v413;
                  v346 = (unsigned __int64)v425-- > v390;
                  if ( v346 )
                    continue;
                }
                goto LABEL_690;
              }
LABEL_658:
              v358 = v413 + 1;
              goto LABEL_692;
            }
LABEL_691:
            v358 = v22;
            goto LABEL_692;
          }
          if ( (unsigned __int64)_X8 >= v349 )
          {
            __asm
            {
              PRFM            #0, [X8,#0x40]
              PRFM            #0, [X8,#0x80]
            }
            ++v354;
            v349 += 256LL;
          }
          __asm { PRFM            #0, [X8,#0x100] }
          v22 = (unsigned __int8 *)_X8;
          _X8 = (_QWORD *)((char *)_X8 + v354);
          if ( (unsigned __int64)_X8 > v19 )
            goto LABEL_550;
        }
        v378 = (char *)(v22 + 8);
        v379 = v353 + 1;
        if ( v348 <= (unsigned __int64)(v22 + 8) )
        {
          v382 = v22 + 8;
          v380 = v453;
LABEL_615:
          if ( (unsigned __int64)v382 < v461 && *v379 == *v382 )
          {
            ++v379;
            ++v382;
          }
          if ( (unsigned __int64)v382 < v452 && *(unsigned __int16 *)v379 == *(unsigned __int16 *)v382 )
          {
            v379 = (_DWORD *)((char *)v379 + 2);
            v382 = (_DWORD *)((char *)v382 + 2);
          }
          if ( (unsigned __int64)v382 < v473 && *(unsigned __int8 *)v379 == *(unsigned __int8 *)v382 )
            v382 = (_DWORD *)((char *)v382 + 1);
          v372 = v473 - 32;
          v387 = (char *)v382 - v378;
        }
        else
        {
          v380 = v453;
          if ( *(_QWORD *)v379 == *(_QWORD *)v378 )
          {
            v381 = 0;
            v379 = v353 + 2;
            v382 = v22 + 16;
            do
            {
              if ( (unsigned __int64)v382 >= v348 )
                goto LABEL_615;
              v384 = *(_QWORD *)v379;
              v379 += 2;
              v383 = v384;
              v386 = *(_QWORD *)v382;
              v382 += 2;
              v385 = v386;
              v381 += 8;
            }
            while ( v383 == v386 );
            v387 = v381 + (__clz(__rbit64(v385 ^ v383)) >> 3);
          }
          else
          {
            v387 = __clz(__rbit64(*(_QWORD *)v378 ^ *(_QWORD *)v379)) >> 3;
          }
          v372 = v473 - 32;
        }
        v407 = v387 + 8;
        v409 = v22 - (unsigned __int8 *)v353;
        if ( (unsigned __int64)v353 <= v380 || v22 <= v5 )
          goto LABEL_691;
        v411 = v22 - 1;
        v412 = (unsigned __int8 *)v353 - 1;
        while ( *v411 == *v412 )
        {
          ++v407;
          v413 = v411 - 1;
          if ( v411 > v5 )
          {
            --v411;
            v346 = (unsigned __int64)v412-- > v380;
            if ( v346 )
              continue;
          }
          goto LABEL_658;
        }
LABEL_690:
        v358 = v411 + 1;
LABEL_692:
        if ( v354 <= 3 )
          *(_DWORD *)(v8 + 4 * v351) = (_DWORD)_X8 - v12;
        v426 = v358 - v5;
        v427 = *(_OWORD **)(v6 + 24);
        if ( (unsigned __int64)v358 > v372 )
        {
          v428 = v5;
          v429 = v409;
          sub_1004DD840(v427, v428, v358);
          v409 = v429;
          v19 = v471;
          v6 = a2;
          goto LABEL_696;
        }
        *v427 = *(_OWORD *)v5;
        v430 = *(_QWORD *)(v6 + 24);
        if ( (unsigned __int64)v426 <= 0x10 )
        {
          *(_QWORD *)(v6 + 24) = v430 + v426;
          v401 = *(_QWORD *)(v6 + 8);
        }
        else
        {
          *(_OWORD *)(v430 + 16) = *((_OWORD *)v5 + 1);
          if ( v426 >= 33 )
          {
            v431 = v430 + v426;
            v432 = (_OWORD *)(v430 + 32);
            v433 = (__int128 *)(v5 + 48);
            do
            {
              *v432 = *(v433 - 1);
              v434 = *v433;
              v433 += 2;
              v432[1] = v434;
              v432 += 2;
            }
            while ( (unsigned __int64)v432 < v431 );
          }
LABEL_696:
          *(_QWORD *)(v6 + 24) += v426;
          v401 = *(_QWORD *)(v6 + 8);
          if ( (unsigned __int64)v426 >= 0x10000 )
          {
            v447 = (unsigned __int64)(v401 - *(_QWORD *)v6) >> 3;
            *(_DWORD *)(v6 + 72) = 1;
            *(_DWORD *)(v6 + 76) = v447;
          }
          v372 = v473 - 32;
        }
        *(_WORD *)(v401 + 4) = v426;
        *(_DWORD *)v401 = v409 + 3;
        v408 = v407 - 3;
        v27 = v28;
        v28 = v409;
        if ( v407 - 3 >= 0x10000 )
          goto LABEL_649;
LABEL_706:
        *(_WORD *)(v401 + 6) = v408;
        *(_QWORD *)(v6 + 8) = v401 + 8;
        v5 = &v358[v407];
        if ( (unsigned __int64)&v358[v407] <= v19 )
        {
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v12 + (unsigned int)(v357 + 2))) >> v466)) = v357 + 2;
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v466)) = (_DWORD)v5 - 2 - v12;
          *(_DWORD *)(v10 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v12 + (unsigned int)(v357 + 2))) >> v470)) = v357 + 2;
          *(_DWORD *)(v10 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v5 - 1)) >> v470)) = (_DWORD)v5 - 1 - v12;
          while ( 1 )
          {
            v121 = v27;
            v27 = v28;
            if ( !(_DWORD)v121 || *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v121] )
              break;
            v435 = (char *)(v5 + 4);
            v436 = &v5[-(unsigned int)v121 + 4];
            if ( v348 <= (unsigned __int64)(v5 + 4) )
            {
              v438 = v5 + 4;
LABEL_718:
              if ( (unsigned __int64)v438 < v461 && *(_DWORD *)v436 == *v438 )
              {
                v436 += 4;
                ++v438;
              }
              if ( (unsigned __int64)v438 < v452 && *(unsigned __int16 *)v436 == *(unsigned __int16 *)v438 )
              {
                v436 += 2;
                v438 = (_DWORD *)((char *)v438 + 2);
              }
              if ( (unsigned __int64)v438 < v473 && *v436 == *(unsigned __int8 *)v438 )
                v438 = (_DWORD *)((char *)v438 + 1);
              v443 = (char *)v438 - v435;
            }
            else if ( *(_QWORD *)v436 == *(_QWORD *)v435 )
            {
              v437 = 0;
              v438 = v5 + 12;
              v436 = &v5[-(unsigned int)v121 + 12];
              do
              {
                if ( (unsigned __int64)v438 >= v348 )
                  goto LABEL_718;
                v440 = *(_QWORD *)v436;
                v436 += 8;
                v439 = v440;
                v442 = *(_QWORD *)v438;
                v438 += 2;
                v441 = v442;
                v437 += 8;
              }
              while ( v439 == v442 );
              v443 = v437 + (__clz(__rbit64(v441 ^ v439)) >> 3);
            }
            else
            {
              v443 = __clz(__rbit64(*(_QWORD *)v435 ^ *(_QWORD *)v436)) >> 3;
            }
            *(_DWORD *)(v10 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)v5) >> v470)) = (_DWORD)v5 - v12;
            *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)v5) >> v466)) = (_DWORD)v5 - v12;
            v444 = *(_OWORD **)(v6 + 24);
            if ( (unsigned __int64)v5 <= v372 )
            {
              *v444 = *(_OWORD *)v5;
            }
            else
            {
              sub_1004DD840(v444, v5, v5);
              v372 = v473 - 32;
              v19 = v471;
              v6 = a2;
            }
            v445 = *(_QWORD *)(v6 + 8);
            *(_WORD *)(v445 + 4) = 0;
            *(_DWORD *)v445 = 1;
            if ( v443 + 1 >= 0x10000 )
            {
              v446 = (unsigned __int64)(v445 - *(_QWORD *)v6) >> 3;
              *(_DWORD *)(v6 + 72) = 2;
              *(_DWORD *)(v6 + 76) = v446;
            }
            *(_WORD *)(v445 + 6) = v443 + 1;
            *(_QWORD *)(v6 + 8) = v445 + 8;
            v5 += v443 + 4;
            v28 = v121;
            v120 = v27;
            if ( (unsigned __int64)v5 > v19 )
              goto LABEL_737;
          }
          v120 = v121;
          v121 = v28;
        }
        else
        {
          v120 = v27;
          v121 = v28;
        }
LABEL_737:
        _X8 = v5 + 1;
        v28 = v121;
        v27 = v120;
        v22 = v5;
        if ( (unsigned __int64)(v5 + 1) > v19 )
          goto LABEL_551;
      }
    }
    goto LABEL_550;
  }
  v475 = -19230;
  v474 = 0xF0DEBC9A78563412LL;
  if ( (unsigned __int64)_X8 > v19 )
    goto LABEL_550;
  v463 = 64 - v9;
  v467 = 64 - v11;
  v30 = v473 - 7;
  v449 = v473 - 1;
  v458 = v473 - 3;
  do
  {
    v31 = (unsigned __int64)(v22 + 256);
    v32 = *(_QWORD *)v22;
    v33 = (0xCF1BBCDCB7A56463LL * *(_QWORD *)v22) >> v463;
    v34 = *(unsigned int *)(v8 + 4 * v33);
    v35 = (unsigned __int64 *)(v12 + v34);
    v36 = 1;
    while ( 1 )
    {
      v37 = (0xCF1BBCDCBFA56300LL * v32) >> v467;
      v38 = *(unsigned int *)(v10 + 4 * v37);
      v39 = (_DWORD)v22 - v12;
      *(_DWORD *)(v10 + 4 * v37) = (_DWORD)v22 - v12;
      *(_DWORD *)(v8 + 4 * v33) = (_DWORD)v22 - v12;
      if ( (_DWORD)v28 )
      {
        v40 = v22 + 1;
        if ( *(_DWORD *)&v22[-(unsigned int)v28 + 1] == *(_DWORD *)(v22 + 1) )
        {
          v52 = (char *)(v22 + 5);
          v53 = &v22[-(unsigned int)v28 + 5];
          if ( v30 <= (unsigned __int64)(v22 + 5) )
          {
            v56 = (unsigned __int16 *)(v22 + 5);
            v57 = v473 - 32;
          }
          else
          {
            v54 = *(_QWORD *)v53;
            if ( v54 != *(_QWORD *)v52 )
            {
              v62 = __clz(__rbit64(*(_QWORD *)v52 ^ v54)) >> 3;
              v57 = v473 - 32;
              goto LABEL_93;
            }
            v55 = 0;
            v56 = (unsigned __int16 *)(v22 + 13);
            v53 = (unsigned __int8 *)v56 - (unsigned int)v28;
            v57 = v473 - 32;
            while ( (unsigned __int64)v56 < v30 )
            {
              v59 = *(_QWORD *)v53;
              v53 += 8;
              v58 = v59;
              v61 = *(_QWORD *)v56;
              v56 += 4;
              v60 = v61;
              v55 += 8;
              if ( v58 != v61 )
              {
                v62 = v55 + (__clz(__rbit64(v60 ^ v58)) >> 3);
                goto LABEL_93;
              }
            }
          }
          if ( (unsigned __int64)v56 < v458 && *(_DWORD *)v53 == *(_DWORD *)v56 )
          {
            v53 += 4;
            v56 += 2;
          }
          if ( (unsigned __int64)v56 < v449 && *(unsigned __int16 *)v53 == *v56 )
          {
            v53 += 2;
            ++v56;
          }
          if ( (unsigned __int64)v56 < v473 && *v53 == *(unsigned __int8 *)v56 )
            v56 = (unsigned __int16 *)((char *)v56 + 1);
          v62 = (char *)v56 - v52;
LABEL_93:
          v83 = v40 - v5;
          v84 = *(_OWORD **)(v6 + 24);
          if ( (unsigned __int64)v40 <= v57 )
          {
            *v84 = *(_OWORD *)v5;
            v87 = *(_QWORD *)(v6 + 24);
            if ( (unsigned __int64)v83 <= 0x10 )
            {
              *(_QWORD *)(v6 + 24) = v87 + v83;
              v86 = *(_QWORD *)(v6 + 8);
              goto LABEL_104;
            }
            *(_OWORD *)(v87 + 16) = *((_OWORD *)v5 + 1);
            if ( v83 >= 33 )
            {
              v88 = v87 + v83;
              v89 = (_OWORD *)(v87 + 32);
              v90 = (__int128 *)(v5 + 48);
              do
              {
                *v89 = *(v90 - 1);
                v91 = *v90;
                v90 += 2;
                v89[1] = v91;
                v89 += 2;
              }
              while ( (unsigned __int64)v89 < v88 );
            }
          }
          else
          {
            v85 = v62;
            sub_1004DD840(v84, v5, v40);
            v83 = v40 - v5;
            v62 = v85;
            v19 = v471;
            v6 = a2;
          }
          *(_QWORD *)(v6 + 24) += v83;
          v86 = *(_QWORD *)(v6 + 8);
          if ( (unsigned __int64)v83 >= 0x10000 )
          {
            v137 = (unsigned __int64)(v86 - *(_QWORD *)v6) >> 3;
            *(_DWORD *)(v6 + 72) = 1;
            *(_DWORD *)(v6 + 76) = v137;
          }
          v57 = v473 - 32;
LABEL_104:
          v92 = v62 + 4;
          *(_WORD *)(v86 + 4) = v83;
          *(_DWORD *)v86 = 1;
          v93 = v62 + 1;
          v94 = v28;
          if ( !((v62 + 1) >> 16) )
            goto LABEL_162;
LABEL_105:
          v95 = (unsigned __int64)(v86 - *(_QWORD *)v6) >> 3;
          *(_DWORD *)(v6 + 72) = 2;
          *(_DWORD *)(v6 + 76) = v95;
          v28 = v94;
          goto LABEL_162;
        }
      }
      v33 = (0xCF1BBCDCB7A56463LL * *_X8) >> v463;
      v41 = (unsigned int)v34 >= v462 ? v35 : &v474;
      if ( *v41 == v32 && v41 == v35 )
        break;
      v43 = (unsigned __int64 *)(v12 + v38);
      v34 = *(unsigned int *)(v8 + 4 * v33);
      v35 = (unsigned __int64 *)(v12 + v34);
      if ( (unsigned int)v38 >= v462 )
        v44 = (unsigned __int64 *)(v12 + v38);
      else
        v44 = &v474;
      if ( *(_DWORD *)v44 == *(_DWORD *)v22 && v44 == v43 )
      {
        v73 = (char *)(v22 + 4);
        v74 = (__int64 *)((char *)v43 + 4);
        if ( v30 <= (unsigned __int64)(v22 + 4) )
        {
          v77 = (unsigned __int16 *)(v22 + 4);
          v75 = v453;
        }
        else
        {
          v75 = v453;
          if ( *v74 != *(_QWORD *)v73 )
          {
            v82 = __clz(__rbit64(*(_QWORD *)v73 ^ *v74)) >> 3;
            goto LABEL_116;
          }
          v76 = 0;
          v74 = (__int64 *)(v12 + 12 + v38);
          v77 = (unsigned __int16 *)(v22 + 12);
          while ( (unsigned __int64)v77 < v30 )
          {
            v79 = *v74++;
            v78 = v79;
            v81 = *(_QWORD *)v77;
            v77 += 4;
            v80 = v81;
            v76 += 8;
            if ( v78 != v81 )
            {
              v82 = v76 + (__clz(__rbit64(v80 ^ v78)) >> 3);
              goto LABEL_116;
            }
          }
        }
        if ( (unsigned __int64)v77 < v458 && *(_DWORD *)v74 == *(_DWORD *)v77 )
        {
          v74 = (__int64 *)((char *)v74 + 4);
          v77 += 2;
        }
        if ( (unsigned __int64)v77 < v449 && *(unsigned __int16 *)v74 == *v77 )
        {
          v74 = (__int64 *)((char *)v74 + 2);
          ++v77;
        }
        if ( (unsigned __int64)v77 < v473 && *(unsigned __int8 *)v74 == *(unsigned __int8 *)v77 )
          v77 = (unsigned __int16 *)((char *)v77 + 1);
        v82 = (char *)v77 - v73;
LABEL_116:
        v92 = v82 + 4;
        v94 = v22 - (unsigned __int8 *)v43;
        if ( (unsigned int)v34 <= v462 || *v35 != *_X8 )
        {
          v57 = v473 - 32;
          goto LABEL_140;
        }
        v99 = (char *)(_X8 + 1);
        v100 = (unsigned __int16 *)(v35 + 1);
        if ( v30 <= (unsigned __int64)(_X8 + 1) )
        {
          v103 = (unsigned __int16 *)(_X8 + 1);
        }
        else
        {
          v101 = *(_QWORD *)v100;
          if ( v101 != *(_QWORD *)v99 )
          {
            v108 = __clz(__rbit64(*(_QWORD *)v99 ^ v101)) >> 3;
LABEL_137:
            v57 = v473 - 32;
            goto LABEL_138;
          }
          v102 = 0;
          v100 = (unsigned __int16 *)(v12 + 16 + v34);
          v103 = (unsigned __int16 *)(_X8 + 2);
          while ( (unsigned __int64)v103 < v30 )
          {
            v105 = *(_QWORD *)v100;
            v100 += 4;
            v104 = v105;
            v107 = *(_QWORD *)v103;
            v103 += 4;
            v106 = v107;
            v102 += 8;
            if ( v104 != v107 )
            {
              v108 = v102 + (__clz(__rbit64(v106 ^ v104)) >> 3);
              goto LABEL_137;
            }
          }
        }
        if ( (unsigned __int64)v103 < v458 && *(_DWORD *)v100 == *(_DWORD *)v103 )
        {
          v100 += 2;
          v103 += 2;
        }
        if ( (unsigned __int64)v103 < v449 && *v100 == *v103 )
        {
          ++v100;
          ++v103;
        }
        if ( (unsigned __int64)v103 < v473 && *(unsigned __int8 *)v100 == *(unsigned __int8 *)v103 )
          v103 = (unsigned __int16 *)((char *)v103 + 1);
        v57 = v473 - 32;
        v108 = (char *)v103 - v99;
LABEL_138:
        v109 = v108 + 8;
        if ( v109 > v92 )
        {
          v43 = v35;
          v22 = (unsigned __int8 *)_X8;
          v94 = (char *)_X8 - (char *)v35;
          v92 = v109;
        }
LABEL_140:
        if ( (unsigned __int64)v43 > v75 && v22 > v5 )
        {
          v98 = v22 - 1;
          v110 = (unsigned __int8 *)v43 - 1;
          while ( *v98 == *v110 )
          {
            ++v92;
            v96 = v98 - 1;
            if ( v98 > v5 )
            {
              --v98;
              v346 = (unsigned __int64)v110-- > v75;
              if ( v346 )
                continue;
            }
            goto LABEL_146;
          }
LABEL_114:
          v40 = v98 + 1;
          goto LABEL_148;
        }
LABEL_147:
        v40 = v22;
        goto LABEL_148;
      }
      if ( (unsigned __int64)_X8 >= v31 )
      {
        __asm
        {
          PRFM            #0, [X8,#0x40]
          PRFM            #0, [X8,#0x80]
        }
        ++v36;
        v31 += 256LL;
      }
      __asm { PRFM            #0, [X8,#0x100] }
      v22 = (unsigned __int8 *)_X8;
      v32 = *_X8;
      _X8 = (_QWORD *)((char *)_X8 + v36);
      if ( (unsigned __int64)_X8 > v19 )
        goto LABEL_550;
    }
    v63 = (char *)(v22 + 8);
    v64 = (unsigned __int16 *)(v35 + 1);
    if ( v30 <= (unsigned __int64)(v22 + 8) )
    {
      v67 = (unsigned __int16 *)(v22 + 8);
      v65 = v453;
      goto LABEL_71;
    }
    v65 = v453;
    if ( *(_QWORD *)v64 == *(_QWORD *)v63 )
    {
      v66 = 0;
      v64 = (unsigned __int16 *)(v35 + 2);
      v67 = (unsigned __int16 *)(v22 + 16);
      while ( (unsigned __int64)v67 < v30 )
      {
        v69 = *(_QWORD *)v64;
        v64 += 4;
        v68 = v69;
        v71 = *(_QWORD *)v67;
        v67 += 4;
        v70 = v71;
        v66 += 8;
        if ( v68 != v71 )
        {
          v72 = v66 + (__clz(__rbit64(v70 ^ v68)) >> 3);
          goto LABEL_107;
        }
      }
LABEL_71:
      if ( (unsigned __int64)v67 < v458 && *(_DWORD *)v64 == *(_DWORD *)v67 )
      {
        v64 += 2;
        v67 += 2;
      }
      if ( (unsigned __int64)v67 < v449 && *v64 == *v67 )
      {
        ++v64;
        ++v67;
      }
      if ( (unsigned __int64)v67 < v473 && *(unsigned __int8 *)v64 == *(unsigned __int8 *)v67 )
        v67 = (unsigned __int16 *)((char *)v67 + 1);
      v57 = v473 - 32;
      v72 = (char *)v67 - v63;
    }
    else
    {
      v72 = __clz(__rbit64(*(_QWORD *)v63 ^ *(_QWORD *)v64)) >> 3;
LABEL_107:
      v57 = v473 - 32;
    }
    v92 = v72 + 8;
    v94 = v22 - (unsigned __int8 *)v35;
    if ( (unsigned __int64)v35 <= v65 || v22 <= v5 )
      goto LABEL_147;
    v96 = v22 - 1;
    v97 = (unsigned __int8 *)v35 - 1;
    while ( *v96 == *v97 )
    {
      ++v92;
      v98 = v96 - 1;
      if ( v96 > v5 )
      {
        --v96;
        v346 = (unsigned __int64)v97-- > v65;
        if ( v346 )
          continue;
      }
      goto LABEL_114;
    }
LABEL_146:
    v40 = v96 + 1;
LABEL_148:
    if ( v36 <= 3 )
      *(_DWORD *)(v8 + 4 * v33) = (_DWORD)_X8 - v12;
    v111 = v40 - v5;
    v112 = *(_OWORD **)(v6 + 24);
    if ( (unsigned __int64)v40 > v57 )
    {
      v113 = v5;
      v114 = v94;
      sub_1004DD840(v112, v113, v40);
      v94 = v114;
      v19 = v471;
      v6 = a2;
      goto LABEL_152;
    }
    *v112 = *(_OWORD *)v5;
    v115 = *(_QWORD *)(v6 + 24);
    if ( (unsigned __int64)v111 <= 0x10 )
    {
      *(_QWORD *)(v6 + 24) = v115 + v111;
      v86 = *(_QWORD *)(v6 + 8);
    }
    else
    {
      *(_OWORD *)(v115 + 16) = *((_OWORD *)v5 + 1);
      if ( v111 >= 33 )
      {
        v116 = v115 + v111;
        v117 = (_OWORD *)(v115 + 32);
        v118 = (__int128 *)(v5 + 48);
        do
        {
          *v117 = *(v118 - 1);
          v119 = *v118;
          v118 += 2;
          v117[1] = v119;
          v117 += 2;
        }
        while ( (unsigned __int64)v117 < v116 );
      }
LABEL_152:
      *(_QWORD *)(v6 + 24) += v111;
      v86 = *(_QWORD *)(v6 + 8);
      if ( (unsigned __int64)v111 >= 0x10000 )
      {
        v136 = (unsigned __int64)(v86 - *(_QWORD *)v6) >> 3;
        *(_DWORD *)(v6 + 72) = 1;
        *(_DWORD *)(v6 + 76) = v136;
      }
      v57 = v473 - 32;
    }
    *(_WORD *)(v86 + 4) = v111;
    *(_DWORD *)v86 = v94 + 3;
    v93 = v92 - 3;
    v27 = v28;
    v28 = v94;
    if ( v92 - 3 >= 0x10000 )
      goto LABEL_105;
LABEL_162:
    *(_WORD *)(v86 + 6) = v93;
    *(_QWORD *)(v6 + 8) = v86 + 8;
    v5 = &v40[v92];
    if ( (unsigned __int64)&v40[v92] > v19 )
    {
      v120 = v27;
      v121 = v28;
      goto LABEL_193;
    }
    v122 = *(_QWORD *)(v12 + (unsigned int)(v39 + 2));
    *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * v122) >> v463)) = v39 + 2;
    *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v463)) = (_DWORD)v5 - 2 - v12;
    *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBFA56300LL * v122) >> v467)) = v39 + 2;
    *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)(v5 - 1)) >> v467)) = (_DWORD)v5 - 1 - v12;
    while ( 2 )
    {
      v121 = v27;
      v27 = v28;
      if ( (_DWORD)v121 && *(_DWORD *)v5 == *(_DWORD *)&v5[-(unsigned int)v121] )
      {
        v123 = (char *)(v5 + 4);
        v124 = &v5[-(unsigned int)v121 + 4];
        if ( v30 > (unsigned __int64)(v5 + 4) )
        {
          if ( *(_QWORD *)v124 == *(_QWORD *)v123 )
          {
            v125 = 0;
            v126 = (unsigned __int16 *)(v5 + 12);
            v124 = &v5[-(unsigned int)v121 + 12];
            while ( (unsigned __int64)v126 < v30 )
            {
              v128 = *(_QWORD *)v124;
              v124 += 8;
              v127 = v128;
              v130 = *(_QWORD *)v126;
              v126 += 4;
              v129 = v130;
              v125 += 8;
              if ( v127 != v130 )
              {
                v131 = v125 + (__clz(__rbit64(v129 ^ v127)) >> 3);
                goto LABEL_185;
              }
            }
LABEL_174:
            if ( (unsigned __int64)v126 < v458 && *(_DWORD *)v124 == *(_DWORD *)v126 )
            {
              v124 += 4;
              v126 += 2;
            }
            if ( (unsigned __int64)v126 < v449 && *(unsigned __int16 *)v124 == *v126 )
            {
              v124 += 2;
              ++v126;
            }
            if ( (unsigned __int64)v126 < v473 && *v124 == *(unsigned __int8 *)v126 )
              v126 = (unsigned __int16 *)((char *)v126 + 1);
            v131 = (char *)v126 - v123;
          }
          else
          {
            v131 = __clz(__rbit64(*(_QWORD *)v123 ^ *(_QWORD *)v124)) >> 3;
          }
LABEL_185:
          v132 = *(_QWORD *)v5;
          *(_DWORD *)(v10 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)v5) >> v467)) = (_DWORD)v5 - v12;
          *(_DWORD *)(v8 + 4 * ((0xCF1BBCDCB7A56463LL * v132) >> v463)) = (_DWORD)v5 - v12;
          v133 = *(_OWORD **)(v6 + 24);
          if ( (unsigned __int64)v5 <= v57 )
          {
            *v133 = *(_OWORD *)v5;
          }
          else
          {
            sub_1004DD840(v133, v5, v5);
            v57 = v473 - 32;
            v19 = v471;
            v6 = a2;
          }
          v134 = *(_QWORD *)(v6 + 8);
          *(_WORD *)(v134 + 4) = 0;
          *(_DWORD *)v134 = 1;
          if ( v131 + 1 >= 0x10000 )
          {
            v135 = (unsigned __int64)(v134 - *(_QWORD *)v6) >> 3;
            *(_DWORD *)(v6 + 72) = 2;
            *(_DWORD *)(v6 + 76) = v135;
          }
          *(_WORD *)(v134 + 6) = v131 + 1;
          *(_QWORD *)(v6 + 8) = v134 + 8;
          v5 += v131 + 4;
          v28 = v121;
          v120 = v27;
          if ( (unsigned __int64)v5 > v19 )
            goto LABEL_193;
          continue;
        }
        v126 = (unsigned __int16 *)(v5 + 4);
        goto LABEL_174;
      }
      break;
    }
    v120 = v121;
    v121 = v28;
LABEL_193:
    _X8 = v5 + 1;
    v28 = v121;
    v27 = v120;
    v22 = v5;
  }
  while ( (unsigned __int64)(v5 + 1) <= v19 );
LABEL_551:
  v344 = v455;
  if ( v456 <= v454 )
    v345 = 0;
  else
    v345 = v456;
  if ( v455 <= v454 )
    v344 = 0;
  if ( (_DWORD)v121 )
  {
    v345 = v121;
    v346 = v456 > v454;
  }
  else
  {
    v346 = 0;
  }
  if ( v346 )
    v344 = v456;
  if ( (_DWORD)v120 )
    v344 = v120;
  *a3 = v345;
  a3[1] = v344;
  return v473 - (_QWORD)v5;
}
