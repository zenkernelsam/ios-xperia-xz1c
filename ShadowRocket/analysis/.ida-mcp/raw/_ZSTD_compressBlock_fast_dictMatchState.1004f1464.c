// _ZSTD_compressBlock_fast_dictMatchState @ 0x1004f1464
unsigned __int64 __fastcall ZSTD_compressBlock_fast_dictMatchState(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        unsigned __int8 *a4,
        __int64 a5)
{
  unsigned __int8 *v5; // x7
  int v6; // w11
  __int64 v7; // x28
  int v8; // w8
  unsigned int v9; // w9
  __int64 v10; // x14
  unsigned __int64 v11; // x19
  __int64 v12; // x27
  unsigned __int64 v13; // x6
  __int64 v14; // x21
  __int64 v15; // x22
  unsigned __int64 *v16; // x9
  unsigned __int64 v17; // x4
  unsigned __int64 v18; // x5
  __int64 v19; // x3
  char *v20; // x10
  unsigned int v21; // w9
  int v22; // w12
  unsigned __int64 v23; // x11
  unsigned __int8 *v30; // x12
  unsigned __int8 *v31; // x24
  char v32; // w30
  char v33; // w17
  __int64 v34; // x11
  unsigned __int64 v35; // x8
  __int64 v36; // x14
  unsigned __int64 v37; // x15
  unsigned __int64 v38; // x9
  __int64 v39; // x10
  unsigned __int8 *v40; // x11
  unsigned __int64 v41; // x16
  __int64 v42; // x8
  unsigned int v43; // w25
  unsigned int v44; // w12
  __int64 v45; // x13
  _DWORD *v46; // x16
  int v47; // w12
  unsigned __int64 v48; // x23
  unsigned __int64 v49; // x26
  bool v50; // cc
  __int64 v51; // x26
  _DWORD *v52; // x14
  unsigned __int64 v53; // x13
  unsigned __int8 *v54; // x26
  unsigned __int64 v55; // x3
  unsigned __int8 *v56; // x23
  __int64 v57; // x0
  unsigned __int8 *v58; // x10
  unsigned __int8 *v59; // x23
  __int64 v60; // x24
  __int64 v61; // x26
  _OWORD *v62; // x0
  __int64 v63; // x8
  unsigned __int64 v64; // x9
  char *v65; // x9
  unsigned __int16 *v66; // x11
  __int64 v67; // x12
  unsigned __int16 *v68; // x10
  __int64 v69; // x13
  __int64 v70; // t1
  __int64 v71; // x14
  __int64 v72; // t1
  unsigned __int64 v73; // x9
  __int64 v74; // x9
  unsigned __int64 v75; // x8
  _OWORD *v76; // x9
  __int128 *v77; // x10
  __int128 v78; // t1
  unsigned __int8 *v79; // x20
  __int64 v80; // x0
  unsigned __int8 *v81; // x13
  __int64 v82; // x20
  unsigned __int8 *v83; // x9
  unsigned __int8 *v84; // x8
  unsigned __int8 *v85; // x10
  __int16 v86; // w9
  __int64 v87; // x10
  unsigned __int64 v88; // x11
  unsigned __int8 *v89; // x9
  unsigned __int8 *v90; // x8
  unsigned __int8 *v91; // x10
  __int64 v92; // x11
  __int64 v93; // x21
  _OWORD *v94; // x0
  unsigned __int64 v95; // x9
  __int64 v96; // x9
  unsigned __int64 v97; // x8
  _OWORD *v98; // x9
  __int128 *v99; // x10
  __int128 v100; // t1
  _OWORD *v101; // x0
  unsigned __int64 v102; // x9
  __int64 v103; // x9
  unsigned __int64 v104; // x8
  _OWORD *v105; // x9
  __int128 *v106; // x10
  __int128 v107; // t1
  __int64 v108; // x8
  __int64 v109; // x20
  __int64 v110; // x8
  unsigned __int64 v111; // x9
  _DWORD *v112; // x9
  unsigned __int64 v113; // x3
  __int64 v114; // x0
  __int64 v115; // x25
  _OWORD *v116; // x0
  __int64 v117; // x8
  unsigned __int64 v118; // x10
  unsigned __int64 v119; // x11
  unsigned __int8 *v122; // x12
  char v123; // w30
  char v124; // w17
  __int64 v125; // x11
  unsigned __int64 v126; // x8
  __int64 v127; // x14
  unsigned __int64 v128; // x15
  unsigned __int64 v129; // x9
  __int64 v130; // x10
  unsigned __int8 *v131; // x11
  unsigned __int64 v132; // x16
  __int64 v133; // x8
  unsigned int v134; // w25
  unsigned int v135; // w12
  __int64 v136; // x13
  _DWORD *v137; // x16
  int v138; // w12
  unsigned __int64 v139; // x23
  unsigned __int64 v140; // x26
  __int64 v142; // x26
  _DWORD *v143; // x14
  unsigned __int64 v144; // x13
  unsigned __int8 *v145; // x26
  unsigned __int64 v146; // x3
  unsigned __int8 *v147; // x23
  __int64 v148; // x0
  unsigned __int8 *v149; // x10
  unsigned __int8 *v150; // x23
  __int64 v151; // x24
  __int64 v152; // x26
  _OWORD *v153; // x0
  __int64 v154; // x8
  unsigned __int64 v155; // x9
  char *v156; // x9
  _DWORD *v157; // x11
  __int64 v158; // x12
  _DWORD *v159; // x10
  __int64 v160; // x13
  __int64 v161; // t1
  __int64 v162; // x14
  __int64 v163; // t1
  unsigned __int64 v164; // x9
  __int64 v165; // x9
  unsigned __int64 v166; // x8
  _OWORD *v167; // x9
  __int128 *v168; // x10
  __int128 v169; // t1
  unsigned __int8 *v170; // x20
  __int64 v171; // x0
  unsigned __int8 *v172; // x13
  __int64 v173; // x20
  unsigned __int8 *v174; // x9
  unsigned __int8 *v175; // x8
  unsigned __int8 *v176; // x10
  __int16 v177; // w9
  __int64 v178; // x10
  unsigned __int64 v179; // x11
  unsigned __int8 *v180; // x9
  unsigned __int8 *v181; // x8
  unsigned __int8 *v182; // x10
  __int64 v183; // x11
  __int64 v184; // x21
  _OWORD *v185; // x0
  unsigned __int64 v186; // x9
  __int64 v187; // x9
  unsigned __int64 v188; // x8
  _OWORD *v189; // x9
  __int128 *v190; // x10
  __int128 v191; // t1
  _OWORD *v192; // x0
  unsigned __int64 v193; // x9
  __int64 v194; // x9
  unsigned __int64 v195; // x8
  _OWORD *v196; // x9
  __int128 *v197; // x10
  __int128 v198; // t1
  __int64 v199; // x8
  unsigned __int64 v200; // x9
  _DWORD *v201; // x9
  unsigned __int64 v202; // x3
  __int64 v203; // x0
  __int64 v204; // x25
  _OWORD *v205; // x0
  __int64 v206; // x8
  unsigned __int64 v207; // x10
  unsigned __int64 v208; // x11
  unsigned __int8 *v211; // x12
  char v212; // w30
  char v213; // w17
  __int64 v214; // x11
  unsigned __int64 v215; // x8
  __int64 v216; // x14
  unsigned __int64 v217; // x15
  unsigned __int64 v218; // x9
  __int64 v219; // x10
  unsigned __int8 *v220; // x11
  unsigned __int64 v221; // x16
  __int64 v222; // x8
  unsigned int v223; // w25
  unsigned int v224; // w12
  __int64 v225; // x13
  _DWORD *v226; // x16
  int v227; // w12
  unsigned __int64 v228; // x23
  unsigned __int64 v229; // x26
  __int64 v231; // x26
  _DWORD *v232; // x14
  unsigned __int64 v233; // x13
  unsigned __int8 *v234; // x26
  unsigned __int64 v235; // x3
  unsigned __int8 *v236; // x23
  __int64 v237; // x0
  unsigned __int8 *v238; // x10
  unsigned __int8 *v239; // x23
  __int64 v240; // x24
  __int64 v241; // x26
  _OWORD *v242; // x0
  __int64 v243; // x8
  unsigned __int64 v244; // x9
  char *v245; // x9
  _DWORD *v246; // x11
  __int64 v247; // x12
  _DWORD *v248; // x10
  __int64 v249; // x13
  __int64 v250; // t1
  __int64 v251; // x14
  __int64 v252; // t1
  unsigned __int64 v253; // x9
  __int64 v254; // x9
  unsigned __int64 v255; // x8
  _OWORD *v256; // x9
  __int128 *v257; // x10
  __int128 v258; // t1
  unsigned __int8 *v259; // x20
  __int64 v260; // x0
  unsigned __int8 *v261; // x13
  __int64 v262; // x20
  unsigned __int8 *v263; // x9
  unsigned __int8 *v264; // x8
  unsigned __int8 *v265; // x10
  __int64 v266; // x11
  __int16 v267; // w9
  __int64 v268; // x10
  unsigned __int64 v269; // x11
  unsigned __int8 *v270; // x9
  unsigned __int8 *v271; // x8
  unsigned __int8 *v272; // x10
  __int64 v273; // x11
  __int64 v274; // x21
  _OWORD *v275; // x0
  unsigned __int64 v276; // x9
  __int64 v277; // x9
  unsigned __int64 v278; // x8
  _OWORD *v279; // x9
  __int128 *v280; // x10
  __int128 v281; // t1
  _OWORD *v282; // x0
  unsigned __int64 v283; // x9
  __int64 v284; // x9
  unsigned __int64 v285; // x8
  _OWORD *v286; // x9
  __int128 *v287; // x10
  __int128 v288; // t1
  __int64 v289; // x8
  unsigned __int64 v290; // x9
  _DWORD *v291; // x9
  unsigned __int64 v292; // x3
  __int64 v293; // x0
  __int64 v294; // x25
  _OWORD *v295; // x0
  __int64 v296; // x8
  unsigned __int64 v297; // x10
  unsigned __int64 v298; // x11
  unsigned __int8 *v301; // x12
  char v303; // w30
  char v304; // w17
  __int64 v305; // x11
  unsigned int v306; // w8
  unsigned int v307; // w14
  int v308; // w15
  unsigned __int64 v309; // x9
  __int64 v310; // x10
  unsigned __int8 *v311; // x11
  unsigned int v312; // w16
  __int64 v313; // x8
  unsigned int v314; // w25
  unsigned int v315; // w12
  int v316; // w13
  _DWORD *v317; // x16
  int v318; // w12
  unsigned __int64 v319; // x23
  unsigned __int64 v320; // x26
  __int64 v322; // x26
  _DWORD *v323; // x14
  unsigned int v324; // w13
  unsigned __int8 *v325; // x26
  unsigned __int64 v326; // x3
  unsigned __int8 *v327; // x23
  __int64 v328; // x0
  unsigned __int8 *v329; // x10
  unsigned __int8 *v330; // x23
  __int64 v331; // x24
  __int64 v332; // x26
  _OWORD *v333; // x0
  __int64 v334; // x8
  unsigned __int64 v335; // x9
  char *v336; // x9
  _DWORD *v337; // x11
  __int64 v338; // x12
  _DWORD *v339; // x10
  __int64 v340; // x13
  __int64 v341; // t1
  __int64 v342; // x14
  __int64 v343; // t1
  unsigned __int64 v344; // x9
  __int64 v345; // x9
  unsigned __int64 v346; // x8
  _OWORD *v347; // x9
  __int128 *v348; // x10
  __int128 v349; // t1
  unsigned __int8 *v350; // x20
  __int64 v351; // x0
  unsigned __int8 *v352; // x13
  __int64 v353; // x20
  unsigned __int8 *v354; // x9
  unsigned __int8 *v355; // x8
  unsigned __int8 *v356; // x10
  __int16 v357; // w9
  __int64 v358; // x10
  unsigned __int64 v359; // x11
  unsigned __int8 *v360; // x9
  unsigned __int8 *v361; // x8
  unsigned __int8 *v362; // x10
  __int64 v363; // x11
  __int64 v364; // x21
  _OWORD *v365; // x0
  unsigned __int64 v366; // x9
  __int64 v367; // x9
  unsigned __int64 v368; // x8
  _OWORD *v369; // x9
  __int128 *v370; // x10
  __int128 v371; // t1
  _OWORD *v372; // x0
  unsigned __int64 v373; // x9
  __int64 v374; // x9
  unsigned __int64 v375; // x8
  _OWORD *v376; // x9
  __int128 *v377; // x10
  __int128 v378; // t1
  __int64 v379; // x8
  unsigned __int64 v380; // x9
  _DWORD *v381; // x9
  unsigned __int64 v382; // x3
  __int64 v383; // x0
  __int64 v384; // x25
  _OWORD *v385; // x0
  __int64 v386; // x8
  unsigned __int64 v387; // x10
  unsigned __int64 v388; // [xsp+0h] [xbp-110h]
  unsigned __int64 v389; // [xsp+0h] [xbp-110h]
  unsigned __int64 v390; // [xsp+0h] [xbp-110h]
  unsigned __int64 v391; // [xsp+0h] [xbp-110h]
  unsigned __int64 v392; // [xsp+28h] [xbp-E8h]
  unsigned __int64 v393; // [xsp+28h] [xbp-E8h]
  unsigned __int64 v394; // [xsp+28h] [xbp-E8h]
  unsigned __int64 v395; // [xsp+28h] [xbp-E8h]
  unsigned __int64 v396; // [xsp+38h] [xbp-D8h]
  unsigned __int64 v397; // [xsp+38h] [xbp-D8h]
  unsigned __int64 v398; // [xsp+38h] [xbp-D8h]
  unsigned __int64 v399; // [xsp+38h] [xbp-D8h]
  unsigned __int64 v400; // [xsp+40h] [xbp-D0h]
  unsigned __int64 v401; // [xsp+40h] [xbp-D0h]
  unsigned __int64 v402; // [xsp+40h] [xbp-D0h]
  unsigned __int64 v403; // [xsp+40h] [xbp-D0h]
  char v404; // [xsp+48h] [xbp-C8h]
  char v405; // [xsp+48h] [xbp-C8h]
  char v406; // [xsp+48h] [xbp-C8h]
  char v407; // [xsp+48h] [xbp-C8h]
  unsigned __int64 v408; // [xsp+50h] [xbp-C0h]
  unsigned __int64 v409; // [xsp+50h] [xbp-C0h]
  unsigned __int64 v410; // [xsp+50h] [xbp-C0h]
  unsigned __int64 v411; // [xsp+50h] [xbp-C0h]
  __int64 v412; // [xsp+58h] [xbp-B8h]
  __int64 v413; // [xsp+58h] [xbp-B8h]
  __int64 v414; // [xsp+58h] [xbp-B8h]
  __int64 v415; // [xsp+58h] [xbp-B8h]
  char v417; // [xsp+68h] [xbp-A8h]
  char v418; // [xsp+68h] [xbp-A8h]
  char v419; // [xsp+68h] [xbp-A8h]
  char v420; // [xsp+68h] [xbp-A8h]
  unsigned __int64 v421; // [xsp+70h] [xbp-A0h]
  unsigned int v422; // [xsp+7Ch] [xbp-94h]
  unsigned __int64 v423; // [xsp+80h] [xbp-90h]
  unsigned __int64 v424; // [xsp+88h] [xbp-88h]
  unsigned __int64 v425; // [xsp+90h] [xbp-80h]
  unsigned __int64 v426; // [xsp+98h] [xbp-78h]
  __int64 v427; // [xsp+A0h] [xbp-70h]
  unsigned __int64 v428; // [xsp+A8h] [xbp-68h]
  __int64 v429; // [xsp+B0h] [xbp-60h]

  v5 = a4;
  v6 = *(_DWORD *)(a1 + 272);
  v7 = *(_QWORD *)(a1 + 112);
  v8 = *(_DWORD *)(a1 + 264);
  v9 = *(_DWORD *)(a1 + 276);
  if ( v9 <= 1 )
    v10 = 1;
  else
    v10 = v9;
  v11 = *(_QWORD *)(a1 + 8);
  v12 = *(unsigned int *)(a1 + 24);
  v426 = (unsigned __int64)&a4[a5];
  v13 = (unsigned __int64)&a4[a5 - 8];
  v15 = *a3;
  v14 = a3[1];
  v16 = *(unsigned __int64 **)(a1 + 248);
  v17 = v16[14];
  v18 = v16[1];
  v428 = v11 + v12;
  v429 = *((unsigned int *)v16 + 6);
  v19 = (unsigned int)v12 + (_DWORD)v18 - (unsigned int)*v16;
  v421 = *v16;
  v20 = (char *)&v5[-v11 - v12 + *v16 - v18 - v429];
  v21 = *((_DWORD *)v16 + 66);
  v22 = *(_DWORD *)(a1 + 296);
  v427 = a2;
  v425 = v13;
  v423 = v18;
  v424 = v17;
  v422 = v12 + v18 - v421;
  if ( v6 == 5 )
  {
    if ( v22 && v21 <= 0x3D )
    {
      v208 = 0;
      do
      {
        _X13 = v17 + v208;
        __asm { PRFM            #2, [X13] }
        v208 += 64LL;
      }
      while ( v208 < 4LL << v21 );
    }
    v211 = &v5[v10];
    if ( (unsigned __int64)&v5[v10] <= v13 )
    {
      v398 = v18 + v429;
      if ( (_DWORD)v20 )
        v31 = v5;
      else
        v31 = v5 + 1;
      v212 = 64 - v8;
      v213 = 56 - v21;
      v406 = 64 - v8;
      v410 = v426 - 32;
      v394 = v426 - 7;
      v402 = v18 - (unsigned int)v19;
      v390 = v18 - 1;
      v214 = v10;
      v419 = 56 - v21;
      v414 = v10;
      while ( 1 )
      {
        v215 = 0xCF1BBCDCBB000000LL * *(_QWORD *)v31;
        v216 = *(unsigned int *)(v17 + ((v215 >> v213 >> 6) & 0x3FFFFFFFFFFFFFCLL));
        v217 = (v215 >> v213) ^ v216;
        v218 = (unsigned __int64)(v31 + 256);
        v219 = v214;
        while ( 1 )
        {
          v220 = v211;
          v221 = v215 >> v212;
          v222 = *(unsigned int *)(v7 + 4 * (v215 >> v212));
          v223 = (_DWORD)v31 - v11;
          v224 = (_DWORD)v31 - v11 - v15 + 1;
          v225 = *(_QWORD *)v220;
          *(_DWORD *)(v7 + 4 * v221) = (_DWORD)v31 - v11;
          if ( v224 - (unsigned int)v12 <= 0xFFFFFFFC )
          {
            v226 = (_DWORD *)(v18 + v224 - (unsigned int)v19);
            if ( v224 >= (unsigned int)v12 )
              v226 = (_DWORD *)(v11 + v224);
            v213 = v419;
            if ( *v226 == *(_DWORD *)(v31 + 1) )
            {
              v234 = v31 + 1;
              if ( v224 >= (unsigned int)v12 )
                v235 = v426;
              else
                v235 = v421;
              v236 = v5;
              v237 = sub_1004ECFC8(v31 + 5, v226 + 1, v426, v235, v428);
              v238 = v236;
              v239 = v31 + 1;
              a2 = v427;
              v240 = v237;
              v241 = v234 - v238;
              v242 = *(_OWORD **)(v427 + 24);
              if ( (unsigned __int64)v239 > v410 )
              {
                sub_1004DD840(v242, v238, v239);
                a2 = v427;
                v13 = v425;
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v212 = v406;
                v213 = v419;
                goto LABEL_290;
              }
              *v242 = *(_OWORD *)v238;
              v254 = *(_QWORD *)(v427 + 24);
              v13 = v425;
              if ( (unsigned __int64)v241 <= 0x10 )
              {
                *(_QWORD *)(v427 + 24) = v254 + v241;
                v243 = *(_QWORD *)(v427 + 8);
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v212 = v406;
                v213 = v419;
              }
              else
              {
                *(_OWORD *)(v254 + 16) = *((_OWORD *)v238 + 1);
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v212 = v406;
                v213 = v419;
                if ( v241 >= 33 )
                {
                  v255 = v254 + v241;
                  v256 = (_OWORD *)(v254 + 32);
                  v257 = (__int128 *)(v238 + 48);
                  do
                  {
                    *v256 = *(v257 - 1);
                    v258 = *v257;
                    v257 += 2;
                    v256[1] = v258;
                    v256 += 2;
                  }
                  while ( (unsigned __int64)v256 < v255 );
                }
LABEL_290:
                *(_QWORD *)(a2 + 24) += v241;
                v243 = *(_QWORD *)(a2 + 8);
                if ( (unsigned __int64)v241 >= 0x10000 )
                {
                  v244 = (unsigned __int64)(v243 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 1;
                  *(_DWORD *)(a2 + 76) = v244;
                }
              }
              v262 = v240 + 4;
              *(_WORD *)(v243 + 4) = v241;
              *(_DWORD *)v243 = 1;
              v267 = v240 + 1;
              v268 = v15;
              if ( !((unsigned __int64)(v240 + 1) >> 16) )
                goto LABEL_359;
LABEL_322:
              v269 = (unsigned __int64)(v243 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v269;
              v15 = v268;
              goto LABEL_359;
            }
          }
          if ( (_BYTE)v217 )
          {
            v227 = *(_DWORD *)v31;
          }
          else
          {
            v228 = (unsigned int)v216;
            v229 = (unsigned __int64)(unsigned int)v216 >> 8;
            v227 = *(_DWORD *)v31;
            if ( (unsigned int)v229 > (unsigned int)v429
              && *(_DWORD *)(v18 + v229) == v227
              && (unsigned int)v222 <= (unsigned int)v12 )
            {
              v259 = v5;
              v260 = sub_1004ECFC8(v31 + 4, v18 + v229 + 4, v426, v421, v428);
              v261 = v259;
              v262 = v260 + 4;
              if ( v31 <= v261 )
              {
                v239 = v31;
                a2 = v427;
                v13 = v425;
                v266 = v422;
              }
              else
              {
                v263 = v31 - 1;
                v264 = (unsigned __int8 *)(v390 + (v228 >> 8));
                a2 = v427;
                v13 = v425;
                while ( *v263 == *v264 )
                {
                  ++v262;
                  v265 = v263 - 1;
                  if ( v263 > v261 )
                  {
                    --v263;
                    v50 = (unsigned __int64)v264-- > v398;
                    if ( v50 )
                      continue;
                  }
                  v266 = v422;
                  v31 = v265 + 1;
                  goto LABEL_346;
                }
                v266 = v422;
                v31 = v263 + 1;
LABEL_346:
                v239 = v31;
              }
              v274 = v31 - v261;
              v282 = *(_OWORD **)(a2 + 24);
              if ( (unsigned __int64)v31 > v410 )
              {
                sub_1004DD840(v282, v261, v31);
                v19 = v422;
                v13 = v425;
                a2 = v427;
                v18 = v423;
                v17 = v424;
                v212 = v406;
                v213 = v419;
                goto LABEL_349;
              }
              *v282 = *(_OWORD *)v261;
              v284 = *(_QWORD *)(a2 + 24);
              v18 = v423;
              v17 = v424;
              v212 = v406;
              v213 = v419;
              if ( (unsigned __int64)v274 <= 0x10 )
              {
                *(_QWORD *)(a2 + 24) = v284 + v274;
                v243 = *(_QWORD *)(a2 + 8);
                v19 = v266;
              }
              else
              {
                *(_OWORD *)(v284 + 16) = *((_OWORD *)v261 + 1);
                v19 = v266;
                if ( v274 >= 33 )
                {
                  v285 = v284 + v274;
                  v286 = (_OWORD *)(v284 + 32);
                  v287 = (__int128 *)(v261 + 48);
                  do
                  {
                    *v286 = *(v287 - 1);
                    v288 = *v287;
                    v287 += 2;
                    v286[1] = v288;
                    v286 += 2;
                  }
                  while ( (unsigned __int64)v286 < v285 );
                }
LABEL_349:
                *(_QWORD *)(a2 + 24) += v274;
                v243 = *(_QWORD *)(a2 + 8);
                if ( (unsigned __int64)v274 >= 0x10000 )
                {
                  v283 = (unsigned __int64)(v243 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 1;
                  *(_DWORD *)(a2 + 76) = v283;
                }
              }
              v268 = v223 - (unsigned int)v19 - (unsigned int)v229;
              goto LABEL_358;
            }
          }
          v231 = v11 + v222;
          v232 = &unk_100675CDA;
          if ( (unsigned int)v222 >= (unsigned int)v12 )
            v232 = (_DWORD *)(v11 + v222);
          if ( v227 == *v232 && (unsigned int)v222 >= (unsigned int)v12 )
            break;
          if ( (unsigned __int64)v220 >= v218 )
            ++v219;
          v211 = &v220[v219];
          if ( (unsigned __int64)&v220[v219] > v13 )
            goto LABEL_384;
          v215 = 0xCF1BBCDCBB000000LL * v225;
          v233 = (0xCF1BBCDCBB000000LL * v225) >> v213;
          v218 += (unsigned __int64)((unsigned __int64)v220 >= v218) << 8;
          LODWORD(v216) = *(_DWORD *)(v17 + ((v233 >> 6) & 0x3FFFFFFFFFFFFFCLL));
          LOBYTE(v217) = v233 ^ v216;
          v31 = v220;
        }
        v245 = (char *)(v31 + 4);
        v246 = (_DWORD *)(v231 + 4);
        if ( v394 <= (unsigned __int64)(v31 + 4) )
        {
          v248 = v31 + 4;
LABEL_304:
          if ( (unsigned __int64)v248 < v426 - 3 && *v246 == *v248 )
          {
            ++v246;
            ++v248;
          }
          if ( (unsigned __int64)v248 < v426 - 1 && *(unsigned __int16 *)v246 == *(unsigned __int16 *)v248 )
          {
            v246 = (_DWORD *)((char *)v246 + 2);
            v248 = (_DWORD *)((char *)v248 + 2);
          }
          if ( (unsigned __int64)v248 < v426 && *(unsigned __int8 *)v246 == *(unsigned __int8 *)v248 )
            v248 = (_DWORD *)((char *)v248 + 1);
          v253 = (char *)v248 - v245;
        }
        else if ( *(_QWORD *)v246 == *(_QWORD *)v245 )
        {
          v247 = 0;
          v246 = (_DWORD *)(v11 + 12 + v222);
          v248 = v31 + 12;
          do
          {
            if ( (unsigned __int64)v248 >= v394 )
              goto LABEL_304;
            v250 = *(_QWORD *)v246;
            v246 += 2;
            v249 = v250;
            v252 = *(_QWORD *)v248;
            v248 += 2;
            v251 = v252;
            v247 += 8;
          }
          while ( v249 == v252 );
          v253 = v247 + (__clz(__rbit64(v251 ^ v249)) >> 3);
        }
        else
        {
          v253 = __clz(__rbit64(*(_QWORD *)v245 ^ *(_QWORD *)v246)) >> 3;
        }
        v262 = v253 + 4;
        if ( v31 <= v5 || (unsigned int)v222 <= (unsigned int)v12 )
        {
          v273 = v19;
          v239 = v31;
        }
        else
        {
          v270 = v31 - 1;
          v271 = (unsigned __int8 *)(v11 - 1 + v222);
          while ( *v270 == *v271 )
          {
            ++v262;
            v272 = v270 - 1;
            if ( v270 > v5 )
            {
              --v270;
              v50 = (unsigned __int64)v271-- > v428;
              if ( v50 )
                continue;
            }
            v273 = v19;
            v239 = v272 + 1;
            goto LABEL_333;
          }
          v273 = v19;
          v239 = v270 + 1;
        }
LABEL_333:
        v274 = v239 - v5;
        v275 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v239 > v410 )
        {
          sub_1004DD840(v275, v5, v239);
          v213 = v419;
          v212 = v406;
          v19 = v422;
          v18 = v423;
          v17 = v424;
          v13 = v425;
          a2 = v427;
          goto LABEL_335;
        }
        *v275 = *(_OWORD *)v5;
        v277 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v274 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v277 + v274;
          v243 = *(_QWORD *)(a2 + 8);
          v19 = v273;
        }
        else
        {
          *(_OWORD *)(v277 + 16) = *((_OWORD *)v5 + 1);
          v19 = v273;
          if ( v274 >= 33 )
          {
            v278 = v277 + v274;
            v279 = (_OWORD *)(v277 + 32);
            v280 = (__int128 *)(v5 + 48);
            do
            {
              *v279 = *(v280 - 1);
              v281 = *v280;
              v280 += 2;
              v279[1] = v281;
              v279 += 2;
            }
            while ( (unsigned __int64)v279 < v278 );
          }
LABEL_335:
          *(_QWORD *)(a2 + 24) += v274;
          v243 = *(_QWORD *)(a2 + 8);
          if ( (unsigned __int64)v274 >= 0x10000 )
          {
            v276 = (unsigned __int64)(v243 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v276;
          }
        }
        v268 = (unsigned int)((_DWORD)v31 - v231);
LABEL_358:
        *(_WORD *)(v243 + 4) = v274;
        *(_DWORD *)v243 = v268 + 3;
        v267 = v262 - 3;
        v14 = v15;
        v15 = v268;
        if ( (unsigned __int64)(v262 - 3) >> 16 )
          goto LABEL_322;
LABEL_359:
        *(_WORD *)(v243 + 6) = v267;
        *(_QWORD *)(a2 + 8) = v243 + 8;
        v31 = &v239[v262];
        if ( (unsigned __int64)&v239[v262] <= v13 )
        {
          *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)(v11 + 2 + v223)) >> v212)) = v223 + 2;
          *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)(v31 - 2)) >> v212)) = (_DWORD)v31 - 2 - v11;
          while ( 1 )
          {
            v109 = v14;
            v14 = v15;
            v289 = (unsigned int)((_DWORD)v31 - v11 - v109);
            v290 = v402;
            if ( (unsigned int)v289 >= (unsigned int)v12 )
              v290 = v11;
            if ( (unsigned int)(v289 - v12) > 0xFFFFFFFC )
              break;
            v291 = (_DWORD *)(v290 + v289);
            if ( *v291 != *(_DWORD *)v31 )
              break;
            if ( (unsigned int)v289 >= (unsigned int)v12 )
              v292 = v426;
            else
              v292 = v421;
            v293 = sub_1004ECFC8(v31 + 4, v291 + 1, v426, v292, v428);
            a2 = v427;
            v294 = v293;
            v295 = *(_OWORD **)(v427 + 24);
            if ( (unsigned __int64)v31 <= v410 )
            {
              *v295 = *(_OWORD *)v31;
            }
            else
            {
              sub_1004DD840(v295, v31, v31);
              a2 = v427;
            }
            v13 = v425;
            v212 = v406;
            v296 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v296 + 4) = 0;
            *(_DWORD *)v296 = 1;
            v18 = v423;
            v17 = v424;
            v19 = v422;
            v213 = v419;
            if ( (unsigned __int64)(v294 + 1) >= 0x10000 )
            {
              v297 = (unsigned __int64)(v296 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v297;
            }
            *(_WORD *)(v296 + 6) = v294 + 1;
            *(_QWORD *)(a2 + 8) = v296 + 8;
            *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)v31) >> v406)) = (_DWORD)v31 - v11;
            v31 += v294 + 4;
            v15 = v109;
            v108 = v14;
            if ( (unsigned __int64)v31 > v425 )
              goto LABEL_377;
          }
          v108 = v109;
          v109 = v15;
        }
        else
        {
          v108 = v14;
          v109 = v15;
        }
LABEL_377:
        v214 = v414;
        v211 = &v31[v414];
        v5 = v31;
        v15 = v109;
        v14 = v108;
        if ( (unsigned __int64)&v31[v414] > v13 )
          goto LABEL_385;
      }
    }
LABEL_384:
    LODWORD(v109) = v15;
    LODWORD(v108) = v14;
    v31 = v5;
    goto LABEL_385;
  }
  if ( v6 == 6 )
  {
    if ( v22 && v21 <= 0x3D )
    {
      v119 = 0;
      do
      {
        _X13 = v17 + v119;
        __asm { PRFM            #2, [X13] }
        v119 += 64LL;
      }
      while ( v119 < 4LL << v21 );
    }
    v122 = &v5[v10];
    if ( (unsigned __int64)&v5[v10] <= v13 )
    {
      v397 = v18 + v429;
      if ( (_DWORD)v20 )
        v31 = v5;
      else
        v31 = v5 + 1;
      v123 = 64 - v8;
      v124 = 56 - v21;
      v405 = 64 - v8;
      v409 = v426 - 32;
      v393 = v426 - 7;
      v401 = v18 - (unsigned int)v19;
      v389 = v18 - 1;
      v125 = v10;
      v418 = 56 - v21;
      v413 = v10;
      while ( 1 )
      {
        v126 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)v31;
        v127 = *(unsigned int *)(v17 + ((v126 >> v124 >> 6) & 0x3FFFFFFFFFFFFFCLL));
        v128 = (v126 >> v124) ^ v127;
        v129 = (unsigned __int64)(v31 + 256);
        v130 = v125;
        while ( 1 )
        {
          v131 = v122;
          v132 = v126 >> v123;
          v133 = *(unsigned int *)(v7 + 4 * (v126 >> v123));
          v134 = (_DWORD)v31 - v11;
          v135 = (_DWORD)v31 - v11 - v15 + 1;
          v136 = *(_QWORD *)v131;
          *(_DWORD *)(v7 + 4 * v132) = (_DWORD)v31 - v11;
          if ( v135 - (unsigned int)v12 <= 0xFFFFFFFC )
          {
            v137 = (_DWORD *)(v18 + v135 - (unsigned int)v19);
            if ( v135 >= (unsigned int)v12 )
              v137 = (_DWORD *)(v11 + v135);
            v124 = v418;
            if ( *v137 == *(_DWORD *)(v31 + 1) )
            {
              v145 = v31 + 1;
              if ( v135 >= (unsigned int)v12 )
                v146 = v426;
              else
                v146 = v421;
              v147 = v5;
              v148 = sub_1004ECFC8(v31 + 5, v137 + 1, v426, v146, v428);
              v149 = v147;
              v150 = v31 + 1;
              a2 = v427;
              v151 = v148;
              v152 = v145 - v149;
              v153 = *(_OWORD **)(v427 + 24);
              if ( (unsigned __int64)v150 > v409 )
              {
                sub_1004DD840(v153, v149, v150);
                a2 = v427;
                v13 = v425;
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v123 = v405;
                v124 = v418;
                goto LABEL_166;
              }
              *v153 = *(_OWORD *)v149;
              v165 = *(_QWORD *)(v427 + 24);
              v13 = v425;
              if ( (unsigned __int64)v152 <= 0x10 )
              {
                *(_QWORD *)(v427 + 24) = v165 + v152;
                v154 = *(_QWORD *)(v427 + 8);
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v123 = v405;
                v124 = v418;
              }
              else
              {
                *(_OWORD *)(v165 + 16) = *((_OWORD *)v149 + 1);
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v123 = v405;
                v124 = v418;
                if ( v152 >= 33 )
                {
                  v166 = v165 + v152;
                  v167 = (_OWORD *)(v165 + 32);
                  v168 = (__int128 *)(v149 + 48);
                  do
                  {
                    *v167 = *(v168 - 1);
                    v169 = *v168;
                    v168 += 2;
                    v167[1] = v169;
                    v167 += 2;
                  }
                  while ( (unsigned __int64)v167 < v166 );
                }
LABEL_166:
                *(_QWORD *)(a2 + 24) += v152;
                v154 = *(_QWORD *)(a2 + 8);
                if ( (unsigned __int64)v152 >= 0x10000 )
                {
                  v155 = (unsigned __int64)(v154 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 1;
                  *(_DWORD *)(a2 + 76) = v155;
                }
              }
              v173 = v151 + 4;
              *(_WORD *)(v154 + 4) = v152;
              *(_DWORD *)v154 = 1;
              v177 = v151 + 1;
              v178 = v15;
              if ( !((unsigned __int64)(v151 + 1) >> 16) )
                goto LABEL_235;
LABEL_198:
              v179 = (unsigned __int64)(v154 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v179;
              v15 = v178;
              goto LABEL_235;
            }
          }
          if ( (_BYTE)v128 )
          {
            v138 = *(_DWORD *)v31;
          }
          else
          {
            v139 = (unsigned int)v127;
            v140 = (unsigned __int64)(unsigned int)v127 >> 8;
            v138 = *(_DWORD *)v31;
            if ( (unsigned int)v140 > (unsigned int)v429
              && *(_DWORD *)(v18 + v140) == v138
              && (unsigned int)v133 <= (unsigned int)v12 )
            {
              v170 = v5;
              v171 = sub_1004ECFC8(v31 + 4, v18 + v140 + 4, v426, v421, v428);
              v172 = v170;
              v173 = v171 + 4;
              if ( v31 <= v172 )
              {
                v150 = v31;
                a2 = v427;
                v18 = v423;
                v17 = v424;
              }
              else
              {
                v174 = v31 - 1;
                v175 = (unsigned __int8 *)(v389 + (v139 >> 8));
                a2 = v427;
                v18 = v423;
                v17 = v424;
                while ( *v174 == *v175 )
                {
                  ++v173;
                  v176 = v174 - 1;
                  if ( v174 > v172 )
                  {
                    --v174;
                    v50 = (unsigned __int64)v175-- > v397;
                    if ( v50 )
                      continue;
                  }
                  v31 = v176 + 1;
                  goto LABEL_222;
                }
                v31 = v174 + 1;
LABEL_222:
                v150 = v31;
              }
              v184 = v31 - v172;
              v192 = *(_OWORD **)(a2 + 24);
              if ( (unsigned __int64)v31 > v409 )
              {
                sub_1004DD840(v192, v172, v31);
                v18 = v423;
                v17 = v424;
                a2 = v427;
                v13 = v425;
                v19 = v422;
                v123 = v405;
                v124 = v418;
                goto LABEL_225;
              }
              *v192 = *(_OWORD *)v172;
              v194 = *(_QWORD *)(a2 + 24);
              v13 = v425;
              v19 = v422;
              v123 = v405;
              v124 = v418;
              if ( (unsigned __int64)v184 <= 0x10 )
              {
                *(_QWORD *)(a2 + 24) = v194 + v184;
                v154 = *(_QWORD *)(a2 + 8);
              }
              else
              {
                *(_OWORD *)(v194 + 16) = *((_OWORD *)v172 + 1);
                if ( v184 >= 33 )
                {
                  v195 = v194 + v184;
                  v196 = (_OWORD *)(v194 + 32);
                  v197 = (__int128 *)(v172 + 48);
                  do
                  {
                    *v196 = *(v197 - 1);
                    v198 = *v197;
                    v197 += 2;
                    v196[1] = v198;
                    v196 += 2;
                  }
                  while ( (unsigned __int64)v196 < v195 );
                }
LABEL_225:
                *(_QWORD *)(a2 + 24) += v184;
                v154 = *(_QWORD *)(a2 + 8);
                if ( (unsigned __int64)v184 >= 0x10000 )
                {
                  v193 = (unsigned __int64)(v154 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 1;
                  *(_DWORD *)(a2 + 76) = v193;
                }
              }
              v178 = v134 - (unsigned int)v19 - (unsigned int)v140;
              goto LABEL_234;
            }
          }
          v142 = v11 + v133;
          v143 = &unk_100675CDA;
          if ( (unsigned int)v133 >= (unsigned int)v12 )
            v143 = (_DWORD *)(v11 + v133);
          if ( v138 == *v143 && (unsigned int)v133 >= (unsigned int)v12 )
            break;
          if ( (unsigned __int64)v131 >= v129 )
            ++v130;
          v122 = &v131[v130];
          if ( (unsigned __int64)&v131[v130] > v13 )
            goto LABEL_384;
          v126 = 0xCF1BBCDCBF9B0000LL * v136;
          v144 = (0xCF1BBCDCBF9B0000LL * v136) >> v124;
          v129 += (unsigned __int64)((unsigned __int64)v131 >= v129) << 8;
          LODWORD(v127) = *(_DWORD *)(v17 + ((v144 >> 6) & 0x3FFFFFFFFFFFFFCLL));
          LOBYTE(v128) = v144 ^ v127;
          v31 = v131;
        }
        v156 = (char *)(v31 + 4);
        v157 = (_DWORD *)(v142 + 4);
        if ( v393 <= (unsigned __int64)(v31 + 4) )
        {
          v159 = v31 + 4;
LABEL_180:
          if ( (unsigned __int64)v159 < v426 - 3 && *v157 == *v159 )
          {
            ++v157;
            ++v159;
          }
          if ( (unsigned __int64)v159 < v426 - 1 && *(unsigned __int16 *)v157 == *(unsigned __int16 *)v159 )
          {
            v157 = (_DWORD *)((char *)v157 + 2);
            v159 = (_DWORD *)((char *)v159 + 2);
          }
          if ( (unsigned __int64)v159 < v426 && *(unsigned __int8 *)v157 == *(unsigned __int8 *)v159 )
            v159 = (_DWORD *)((char *)v159 + 1);
          v164 = (char *)v159 - v156;
        }
        else if ( *(_QWORD *)v157 == *(_QWORD *)v156 )
        {
          v158 = 0;
          v157 = (_DWORD *)(v11 + 12 + v133);
          v159 = v31 + 12;
          do
          {
            if ( (unsigned __int64)v159 >= v393 )
              goto LABEL_180;
            v161 = *(_QWORD *)v157;
            v157 += 2;
            v160 = v161;
            v163 = *(_QWORD *)v159;
            v159 += 2;
            v162 = v163;
            v158 += 8;
          }
          while ( v160 == v163 );
          v164 = v158 + (__clz(__rbit64(v162 ^ v160)) >> 3);
        }
        else
        {
          v164 = __clz(__rbit64(*(_QWORD *)v156 ^ *(_QWORD *)v157)) >> 3;
        }
        v173 = v164 + 4;
        if ( v31 <= v5 || (unsigned int)v133 <= (unsigned int)v12 )
        {
          v183 = v19;
          v150 = v31;
        }
        else
        {
          v180 = v31 - 1;
          v181 = (unsigned __int8 *)(v11 - 1 + v133);
          while ( *v180 == *v181 )
          {
            ++v173;
            v182 = v180 - 1;
            if ( v180 > v5 )
            {
              --v180;
              v50 = (unsigned __int64)v181-- > v428;
              if ( v50 )
                continue;
            }
            v183 = v19;
            v150 = v182 + 1;
            goto LABEL_209;
          }
          v183 = v19;
          v150 = v180 + 1;
        }
LABEL_209:
        v184 = v150 - v5;
        v185 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v150 > v409 )
        {
          sub_1004DD840(v185, v5, v150);
          v124 = v418;
          v123 = v405;
          v19 = v422;
          v18 = v423;
          v17 = v424;
          v13 = v425;
          a2 = v427;
          goto LABEL_211;
        }
        *v185 = *(_OWORD *)v5;
        v187 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v184 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v187 + v184;
          v154 = *(_QWORD *)(a2 + 8);
          v19 = v183;
        }
        else
        {
          *(_OWORD *)(v187 + 16) = *((_OWORD *)v5 + 1);
          v19 = v183;
          if ( v184 >= 33 )
          {
            v188 = v187 + v184;
            v189 = (_OWORD *)(v187 + 32);
            v190 = (__int128 *)(v5 + 48);
            do
            {
              *v189 = *(v190 - 1);
              v191 = *v190;
              v190 += 2;
              v189[1] = v191;
              v189 += 2;
            }
            while ( (unsigned __int64)v189 < v188 );
          }
LABEL_211:
          *(_QWORD *)(a2 + 24) += v184;
          v154 = *(_QWORD *)(a2 + 8);
          if ( (unsigned __int64)v184 >= 0x10000 )
          {
            v186 = (unsigned __int64)(v154 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v186;
          }
        }
        v178 = (unsigned int)((_DWORD)v31 - v142);
LABEL_234:
        *(_WORD *)(v154 + 4) = v184;
        *(_DWORD *)v154 = v178 + 3;
        v177 = v173 - 3;
        v14 = v15;
        v15 = v178;
        if ( (unsigned __int64)(v173 - 3) >> 16 )
          goto LABEL_198;
LABEL_235:
        *(_WORD *)(v154 + 6) = v177;
        *(_QWORD *)(a2 + 8) = v154 + 8;
        v31 = &v150[v173];
        if ( (unsigned __int64)&v150[v173] <= v13 )
        {
          *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v11 + 2 + v134)) >> v123)) = v134 + 2;
          *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v31 - 2)) >> v123)) = (_DWORD)v31 - 2 - v11;
          while ( 1 )
          {
            v109 = v14;
            v14 = v15;
            v199 = (unsigned int)((_DWORD)v31 - v11 - v109);
            v200 = v401;
            if ( (unsigned int)v199 >= (unsigned int)v12 )
              v200 = v11;
            if ( (unsigned int)(v199 - v12) > 0xFFFFFFFC )
              break;
            v201 = (_DWORD *)(v200 + v199);
            if ( *v201 != *(_DWORD *)v31 )
              break;
            if ( (unsigned int)v199 >= (unsigned int)v12 )
              v202 = v426;
            else
              v202 = v421;
            v203 = sub_1004ECFC8(v31 + 4, v201 + 1, v426, v202, v428);
            a2 = v427;
            v204 = v203;
            v205 = *(_OWORD **)(v427 + 24);
            if ( (unsigned __int64)v31 <= v409 )
            {
              *v205 = *(_OWORD *)v31;
            }
            else
            {
              sub_1004DD840(v205, v31, v31);
              a2 = v427;
            }
            v13 = v425;
            v123 = v405;
            v206 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v206 + 4) = 0;
            *(_DWORD *)v206 = 1;
            v18 = v423;
            v17 = v424;
            v19 = v422;
            v124 = v418;
            if ( (unsigned __int64)(v204 + 1) >= 0x10000 )
            {
              v207 = (unsigned __int64)(v206 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v207;
            }
            *(_WORD *)(v206 + 6) = v204 + 1;
            *(_QWORD *)(a2 + 8) = v206 + 8;
            *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)v31) >> v405)) = (_DWORD)v31 - v11;
            v31 += v204 + 4;
            v15 = v109;
            v108 = v14;
            if ( (unsigned __int64)v31 > v425 )
              goto LABEL_253;
          }
          v108 = v109;
          v109 = v15;
        }
        else
        {
          v108 = v14;
          v109 = v15;
        }
LABEL_253:
        v125 = v413;
        v122 = &v31[v413];
        v5 = v31;
        v15 = v109;
        v14 = v108;
        if ( (unsigned __int64)&v31[v413] > v13 )
          goto LABEL_385;
      }
    }
    goto LABEL_384;
  }
  if ( v6 != 7 )
  {
    if ( v22 && v21 <= 0x3D )
    {
      v298 = 0;
      do
      {
        _X13 = v17 + v298;
        __asm { PRFM            #2, [X13] }
        v298 += 64LL;
      }
      while ( v298 < 4LL << v21 );
    }
    v301 = &v5[v10];
    if ( (unsigned __int64)&v5[v10] <= v13 )
    {
      v399 = v18 + v429;
      if ( (_DWORD)v20 )
        v31 = v5;
      else
        v31 = v5 + 1;
      v303 = 32 - v8;
      v304 = 24 - v21;
      v411 = v426 - 32;
      v415 = v10;
      v395 = v426 - 7;
      v403 = v18 - (unsigned int)v19;
      v391 = v18 - 1;
      v305 = v10;
      v407 = 32 - v8;
      v420 = 24 - v21;
      while ( 1 )
      {
        v306 = -1640531535 * *(_DWORD *)v31;
        v307 = *(_DWORD *)(v17 + 4LL * (v306 >> v304 >> 8));
        v308 = (v306 >> v304) ^ v307;
        v309 = (unsigned __int64)(v31 + 256);
        v310 = v305;
        while ( 1 )
        {
          v311 = v301;
          v312 = v306 >> v303;
          v313 = *(unsigned int *)(v7 + 4LL * (v306 >> v303));
          v314 = (_DWORD)v31 - v11;
          v315 = (_DWORD)v31 - v11 - v15 + 1;
          v316 = *(_DWORD *)v311;
          *(_DWORD *)(v7 + 4LL * v312) = (_DWORD)v31 - v11;
          if ( v315 - (unsigned int)v12 <= 0xFFFFFFFC )
          {
            v317 = (_DWORD *)(v18 + v315 - (unsigned int)v19);
            if ( v315 >= (unsigned int)v12 )
              v317 = (_DWORD *)(v11 + v315);
            v304 = v420;
            if ( *v317 == *(_DWORD *)(v31 + 1) )
            {
              v325 = v31 + 1;
              if ( v315 >= (unsigned int)v12 )
                v326 = v426;
              else
                v326 = v421;
              v327 = v5;
              v328 = sub_1004ECFC8(v31 + 5, v317 + 1, v426, v326, v428);
              v329 = v327;
              v330 = v31 + 1;
              a2 = v427;
              v331 = v328;
              v332 = v325 - v329;
              v333 = *(_OWORD **)(v427 + 24);
              if ( (unsigned __int64)v330 > v411 )
              {
                sub_1004DD840(v333, v329, v330);
                a2 = v427;
                v13 = v425;
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v303 = v407;
                v304 = v420;
                goto LABEL_416;
              }
              *v333 = *(_OWORD *)v329;
              v345 = *(_QWORD *)(v427 + 24);
              v13 = v425;
              if ( (unsigned __int64)v332 <= 0x10 )
              {
                *(_QWORD *)(v427 + 24) = v345 + v332;
                v334 = *(_QWORD *)(v427 + 8);
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v303 = v407;
                v304 = v420;
              }
              else
              {
                *(_OWORD *)(v345 + 16) = *((_OWORD *)v329 + 1);
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v303 = v407;
                v304 = v420;
                if ( v332 >= 33 )
                {
                  v346 = v345 + v332;
                  v347 = (_OWORD *)(v345 + 32);
                  v348 = (__int128 *)(v329 + 48);
                  do
                  {
                    *v347 = *(v348 - 1);
                    v349 = *v348;
                    v348 += 2;
                    v347[1] = v349;
                    v347 += 2;
                  }
                  while ( (unsigned __int64)v347 < v346 );
                }
LABEL_416:
                *(_QWORD *)(a2 + 24) += v332;
                v334 = *(_QWORD *)(a2 + 8);
                if ( (unsigned __int64)v332 >= 0x10000 )
                {
                  v335 = (unsigned __int64)(v334 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 1;
                  *(_DWORD *)(a2 + 76) = v335;
                }
              }
              v353 = v331 + 4;
              *(_WORD *)(v334 + 4) = v332;
              *(_DWORD *)v334 = 1;
              v357 = v331 + 1;
              v358 = v15;
              if ( !((unsigned __int64)(v331 + 1) >> 16) )
                goto LABEL_485;
LABEL_448:
              v359 = (unsigned __int64)(v334 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v359;
              v15 = v358;
              goto LABEL_485;
            }
          }
          if ( (_BYTE)v308 )
          {
            v318 = *(_DWORD *)v31;
          }
          else
          {
            v319 = v307;
            v320 = (unsigned __int64)v307 >> 8;
            v318 = *(_DWORD *)v31;
            if ( (unsigned int)v320 > (unsigned int)v429
              && *(_DWORD *)(v18 + v320) == v318
              && (unsigned int)v313 <= (unsigned int)v12 )
            {
              v350 = v5;
              v351 = sub_1004ECFC8(v31 + 4, v18 + v320 + 4, v426, v421, v428);
              v352 = v350;
              v353 = v351 + 4;
              if ( v31 <= v352 )
              {
                v330 = v31;
                a2 = v427;
              }
              else
              {
                v354 = v31 - 1;
                v355 = (unsigned __int8 *)(v391 + (v319 >> 8));
                a2 = v427;
                while ( *v354 == *v355 )
                {
                  ++v353;
                  v356 = v354 - 1;
                  if ( v354 > v352 )
                  {
                    --v354;
                    v50 = (unsigned __int64)v355-- > v399;
                    if ( v50 )
                      continue;
                  }
                  v31 = v356 + 1;
                  goto LABEL_472;
                }
                v31 = v354 + 1;
LABEL_472:
                v330 = v31;
              }
              v364 = v31 - v352;
              v372 = *(_OWORD **)(a2 + 24);
              if ( (unsigned __int64)v31 > v411 )
              {
                sub_1004DD840(v372, v352, v31);
                a2 = v427;
                v13 = v425;
                v18 = v423;
                v17 = v424;
                v19 = v422;
                v303 = v407;
                v304 = v420;
                goto LABEL_475;
              }
              *v372 = *(_OWORD *)v352;
              v374 = *(_QWORD *)(a2 + 24);
              v13 = v425;
              v18 = v423;
              v17 = v424;
              v19 = v422;
              v303 = v407;
              v304 = v420;
              if ( (unsigned __int64)v364 <= 0x10 )
              {
                *(_QWORD *)(a2 + 24) = v374 + v364;
                v334 = *(_QWORD *)(a2 + 8);
              }
              else
              {
                *(_OWORD *)(v374 + 16) = *((_OWORD *)v352 + 1);
                if ( v364 >= 33 )
                {
                  v375 = v374 + v364;
                  v376 = (_OWORD *)(v374 + 32);
                  v377 = (__int128 *)(v352 + 48);
                  do
                  {
                    *v376 = *(v377 - 1);
                    v378 = *v377;
                    v377 += 2;
                    v376[1] = v378;
                    v376 += 2;
                  }
                  while ( (unsigned __int64)v376 < v375 );
                }
LABEL_475:
                *(_QWORD *)(a2 + 24) += v364;
                v334 = *(_QWORD *)(a2 + 8);
                if ( (unsigned __int64)v364 >= 0x10000 )
                {
                  v373 = (unsigned __int64)(v334 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 1;
                  *(_DWORD *)(a2 + 76) = v373;
                }
              }
              v358 = v314 - (unsigned int)v19 - (unsigned int)v320;
              goto LABEL_484;
            }
          }
          v322 = v11 + v313;
          v323 = &unk_100675CDA;
          if ( (unsigned int)v313 >= (unsigned int)v12 )
            v323 = (_DWORD *)(v11 + v313);
          if ( v318 == *v323 && (unsigned int)v313 >= (unsigned int)v12 )
            break;
          if ( (unsigned __int64)v311 >= v309 )
            ++v310;
          v301 = &v311[v310];
          if ( (unsigned __int64)&v311[v310] > v13 )
            goto LABEL_384;
          v306 = -1640531535 * v316;
          v324 = (unsigned int)(-1640531535 * v316) >> v304;
          v309 += (unsigned __int64)((unsigned __int64)v311 >= v309) << 8;
          v307 = *(_DWORD *)(v17 + 4LL * (v324 >> 8));
          LOBYTE(v308) = v307 ^ v324;
          v31 = v311;
        }
        v336 = (char *)(v31 + 4);
        v337 = (_DWORD *)(v322 + 4);
        if ( v395 <= (unsigned __int64)(v31 + 4) )
        {
          v339 = v31 + 4;
LABEL_430:
          if ( (unsigned __int64)v339 < v426 - 3 && *v337 == *v339 )
          {
            ++v337;
            ++v339;
          }
          if ( (unsigned __int64)v339 < v426 - 1 && *(unsigned __int16 *)v337 == *(unsigned __int16 *)v339 )
          {
            v337 = (_DWORD *)((char *)v337 + 2);
            v339 = (_DWORD *)((char *)v339 + 2);
          }
          if ( (unsigned __int64)v339 < v426 && *(unsigned __int8 *)v337 == *(unsigned __int8 *)v339 )
            v339 = (_DWORD *)((char *)v339 + 1);
          v344 = (char *)v339 - v336;
        }
        else if ( *(_QWORD *)v337 == *(_QWORD *)v336 )
        {
          v338 = 0;
          v337 = (_DWORD *)(v11 + 12 + v313);
          v339 = v31 + 12;
          do
          {
            if ( (unsigned __int64)v339 >= v395 )
              goto LABEL_430;
            v341 = *(_QWORD *)v337;
            v337 += 2;
            v340 = v341;
            v343 = *(_QWORD *)v339;
            v339 += 2;
            v342 = v343;
            v338 += 8;
          }
          while ( v340 == v343 );
          v344 = v338 + (__clz(__rbit64(v342 ^ v340)) >> 3);
        }
        else
        {
          v344 = __clz(__rbit64(*(_QWORD *)v336 ^ *(_QWORD *)v337)) >> 3;
        }
        v353 = v344 + 4;
        if ( v31 <= v5 || (unsigned int)v313 <= (unsigned int)v12 )
        {
          v363 = v19;
          v330 = v31;
        }
        else
        {
          v360 = v31 - 1;
          v361 = (unsigned __int8 *)(v11 - 1 + v313);
          while ( *v360 == *v361 )
          {
            ++v353;
            v362 = v360 - 1;
            if ( v360 > v5 )
            {
              --v360;
              v50 = (unsigned __int64)v361-- > v428;
              if ( v50 )
                continue;
            }
            v363 = v19;
            v330 = v362 + 1;
            goto LABEL_459;
          }
          v363 = v19;
          v330 = v360 + 1;
        }
LABEL_459:
        v364 = v330 - v5;
        v365 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v330 > v411 )
        {
          sub_1004DD840(v365, v5, v330);
          v304 = v420;
          v303 = v407;
          v19 = v422;
          v18 = v423;
          v17 = v424;
          v13 = v425;
          a2 = v427;
          goto LABEL_461;
        }
        *v365 = *(_OWORD *)v5;
        v367 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v364 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v367 + v364;
          v334 = *(_QWORD *)(a2 + 8);
          v19 = v363;
        }
        else
        {
          *(_OWORD *)(v367 + 16) = *((_OWORD *)v5 + 1);
          v19 = v363;
          if ( v364 >= 33 )
          {
            v368 = v367 + v364;
            v369 = (_OWORD *)(v367 + 32);
            v370 = (__int128 *)(v5 + 48);
            do
            {
              *v369 = *(v370 - 1);
              v371 = *v370;
              v370 += 2;
              v369[1] = v371;
              v369 += 2;
            }
            while ( (unsigned __int64)v369 < v368 );
          }
LABEL_461:
          *(_QWORD *)(a2 + 24) += v364;
          v334 = *(_QWORD *)(a2 + 8);
          if ( (unsigned __int64)v364 >= 0x10000 )
          {
            v366 = (unsigned __int64)(v334 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v366;
          }
        }
        v358 = (unsigned int)((_DWORD)v31 - v322);
LABEL_484:
        *(_WORD *)(v334 + 4) = v364;
        *(_DWORD *)v334 = v358 + 3;
        v357 = v353 - 3;
        v14 = v15;
        v15 = v358;
        if ( (unsigned __int64)(v353 - 3) >> 16 )
          goto LABEL_448;
LABEL_485:
        *(_WORD *)(v334 + 6) = v357;
        *(_QWORD *)(a2 + 8) = v334 + 8;
        v31 = &v330[v353];
        if ( (unsigned __int64)&v330[v353] <= v13 )
        {
          *(_DWORD *)(v7 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v11 + 2 + v314)) >> v303)) = v314 + 2;
          *(_DWORD *)(v7 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v31 - 2)) >> v303)) = (_DWORD)v31 - 2 - v11;
          while ( 1 )
          {
            v109 = v14;
            v14 = v15;
            v379 = (unsigned int)((_DWORD)v31 - v11 - v109);
            v380 = v403;
            if ( (unsigned int)v379 >= (unsigned int)v12 )
              v380 = v11;
            if ( (unsigned int)(v379 - v12) > 0xFFFFFFFC )
              break;
            v381 = (_DWORD *)(v380 + v379);
            if ( *v381 != *(_DWORD *)v31 )
              break;
            if ( (unsigned int)v379 >= (unsigned int)v12 )
              v382 = v426;
            else
              v382 = v421;
            v383 = sub_1004ECFC8(v31 + 4, v381 + 1, v426, v382, v428);
            a2 = v427;
            v384 = v383;
            v385 = *(_OWORD **)(v427 + 24);
            if ( (unsigned __int64)v31 <= v411 )
            {
              *v385 = *(_OWORD *)v31;
            }
            else
            {
              sub_1004DD840(v385, v31, v31);
              a2 = v427;
            }
            v13 = v425;
            v303 = v407;
            v386 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v386 + 4) = 0;
            *(_DWORD *)v386 = 1;
            v18 = v423;
            v17 = v424;
            v19 = v422;
            v304 = v420;
            if ( (unsigned __int64)(v384 + 1) >= 0x10000 )
            {
              v387 = (unsigned __int64)(v386 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v387;
            }
            *(_WORD *)(v386 + 6) = v384 + 1;
            *(_QWORD *)(a2 + 8) = v386 + 8;
            *(_DWORD *)(v7 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)v31) >> v407)) = (_DWORD)v31 - v11;
            v31 += v384 + 4;
            v15 = v109;
            v108 = v14;
            if ( (unsigned __int64)v31 > v425 )
              goto LABEL_503;
          }
          v108 = v109;
          v109 = v15;
        }
        else
        {
          v108 = v14;
          v109 = v15;
        }
LABEL_503:
        v305 = v415;
        v301 = &v31[v415];
        v5 = v31;
        v15 = v109;
        v14 = v108;
        if ( (unsigned __int64)&v31[v415] > v13 )
          goto LABEL_385;
      }
    }
    goto LABEL_384;
  }
  if ( v22 && v21 <= 0x3D )
  {
    v23 = 0;
    do
    {
      _X13 = v17 + v23;
      __asm { PRFM            #2, [X13] }
      v23 += 64LL;
    }
    while ( v23 < 4LL << v21 );
  }
  v30 = &v5[v10];
  if ( (unsigned __int64)&v5[v10] > v13 )
    goto LABEL_384;
  v396 = v18 + v429;
  if ( (_DWORD)v20 )
    v31 = v5;
  else
    v31 = v5 + 1;
  v32 = 64 - v8;
  v33 = 56 - v21;
  v404 = 64 - v8;
  v408 = v426 - 32;
  v392 = v426 - 7;
  v400 = v18 - (unsigned int)v19;
  v388 = v18 - 1;
  v34 = v10;
  v417 = 56 - v21;
  v412 = v10;
  do
  {
    v35 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)v31;
    v36 = *(unsigned int *)(v17 + ((v35 >> v33 >> 6) & 0x3FFFFFFFFFFFFFCLL));
    v37 = (v35 >> v33) ^ v36;
    v38 = (unsigned __int64)(v31 + 256);
    v39 = v34;
    while ( 1 )
    {
      v40 = v30;
      v41 = v35 >> v32;
      v42 = *(unsigned int *)(v7 + 4 * (v35 >> v32));
      v43 = (_DWORD)v31 - v11;
      v44 = (_DWORD)v31 - v11 - v15 + 1;
      v45 = *(_QWORD *)v40;
      *(_DWORD *)(v7 + 4 * v41) = (_DWORD)v31 - v11;
      if ( v44 - (unsigned int)v12 <= 0xFFFFFFFC )
      {
        v46 = (_DWORD *)(v18 + v44 - (unsigned int)v19);
        if ( v44 >= (unsigned int)v12 )
          v46 = (_DWORD *)(v11 + v44);
        v33 = v417;
        if ( *v46 == *(_DWORD *)(v31 + 1) )
        {
          v54 = v31 + 1;
          if ( v44 >= (unsigned int)v12 )
            v55 = v426;
          else
            v55 = v421;
          v56 = v5;
          v57 = sub_1004ECFC8(v31 + 5, v46 + 1, v426, v55, v428);
          v58 = v56;
          v59 = v31 + 1;
          a2 = v427;
          v60 = v57;
          v61 = v54 - v58;
          v62 = *(_OWORD **)(v427 + 24);
          if ( (unsigned __int64)v59 <= v408 )
          {
            *v62 = *(_OWORD *)v58;
            v74 = *(_QWORD *)(v427 + 24);
            v13 = v425;
            if ( (unsigned __int64)v61 <= 0x10 )
            {
              *(_QWORD *)(v427 + 24) = v74 + v61;
              v63 = *(_QWORD *)(v427 + 8);
              v18 = v423;
              v17 = v424;
              v19 = v422;
              v32 = v404;
              v33 = v417;
              goto LABEL_73;
            }
            *(_OWORD *)(v74 + 16) = *((_OWORD *)v58 + 1);
            v18 = v423;
            v17 = v424;
            v19 = v422;
            v32 = v404;
            v33 = v417;
            if ( v61 >= 33 )
            {
              v75 = v74 + v61;
              v76 = (_OWORD *)(v74 + 32);
              v77 = (__int128 *)(v58 + 48);
              do
              {
                *v76 = *(v77 - 1);
                v78 = *v77;
                v77 += 2;
                v76[1] = v78;
                v76 += 2;
              }
              while ( (unsigned __int64)v76 < v75 );
            }
          }
          else
          {
            sub_1004DD840(v62, v58, v59);
            a2 = v427;
            v13 = v425;
            v18 = v423;
            v17 = v424;
            v19 = v422;
            v32 = v404;
            v33 = v417;
          }
          *(_QWORD *)(a2 + 24) += v61;
          v63 = *(_QWORD *)(a2 + 8);
          if ( (unsigned __int64)v61 >= 0x10000 )
          {
            v64 = (unsigned __int64)(v63 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v64;
          }
LABEL_73:
          v82 = v60 + 4;
          *(_WORD *)(v63 + 4) = v61;
          *(_DWORD *)v63 = 1;
          v86 = v60 + 1;
          v87 = v15;
          if ( !((unsigned __int64)(v60 + 1) >> 16) )
            goto LABEL_111;
LABEL_74:
          v88 = (unsigned __int64)(v63 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v88;
          v15 = v87;
          goto LABEL_111;
        }
      }
      if ( (_BYTE)v37 )
      {
        v47 = *(_DWORD *)v31;
        goto LABEL_29;
      }
      v48 = (unsigned int)v36;
      v49 = (unsigned __int64)(unsigned int)v36 >> 8;
      v47 = *(_DWORD *)v31;
      if ( (unsigned int)v49 > (unsigned int)v429 )
      {
        v50 = *(_DWORD *)(v18 + v49) != v47 || (unsigned int)v42 > (unsigned int)v12;
        if ( !v50 )
        {
          v79 = v5;
          v80 = sub_1004ECFC8(v31 + 4, v18 + v49 + 4, v426, v421, v428);
          v81 = v79;
          v82 = v80 + 4;
          if ( v31 <= v81 )
          {
            v59 = v31;
            a2 = v427;
          }
          else
          {
            v83 = v31 - 1;
            v84 = (unsigned __int8 *)(v388 + (v48 >> 8));
            a2 = v427;
            while ( *v83 == *v84 )
            {
              ++v82;
              v85 = v83 - 1;
              if ( v83 > v81 )
              {
                --v83;
                v50 = (unsigned __int64)v84-- > v396;
                if ( v50 )
                  continue;
              }
              v31 = v85 + 1;
              goto LABEL_98;
            }
            v31 = v83 + 1;
LABEL_98:
            v59 = v31;
          }
          v93 = v31 - v81;
          v101 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v31 > v408 )
          {
            sub_1004DD840(v101, v81, v31);
            a2 = v427;
            v13 = v425;
            v18 = v423;
            v17 = v424;
            v19 = v422;
            v32 = v404;
            v33 = v417;
            goto LABEL_101;
          }
          *v101 = *(_OWORD *)v81;
          v103 = *(_QWORD *)(a2 + 24);
          v13 = v425;
          v18 = v423;
          v17 = v424;
          v19 = v422;
          v32 = v404;
          v33 = v417;
          if ( (unsigned __int64)v93 <= 0x10 )
          {
            *(_QWORD *)(a2 + 24) = v103 + v93;
            v63 = *(_QWORD *)(a2 + 8);
          }
          else
          {
            *(_OWORD *)(v103 + 16) = *((_OWORD *)v81 + 1);
            if ( v93 >= 33 )
            {
              v104 = v103 + v93;
              v105 = (_OWORD *)(v103 + 32);
              v106 = (__int128 *)(v81 + 48);
              do
              {
                *v105 = *(v106 - 1);
                v107 = *v106;
                v106 += 2;
                v105[1] = v107;
                v105 += 2;
              }
              while ( (unsigned __int64)v105 < v104 );
            }
LABEL_101:
            *(_QWORD *)(a2 + 24) += v93;
            v63 = *(_QWORD *)(a2 + 8);
            if ( (unsigned __int64)v93 >= 0x10000 )
            {
              v102 = (unsigned __int64)(v63 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 1;
              *(_DWORD *)(a2 + 76) = v102;
            }
          }
          v87 = v43 - (unsigned int)v19 - (unsigned int)v49;
          goto LABEL_110;
        }
      }
LABEL_29:
      v51 = v11 + v42;
      v52 = &unk_100675CDA;
      if ( (unsigned int)v42 >= (unsigned int)v12 )
        v52 = (_DWORD *)(v11 + v42);
      if ( v47 == *v52 && (unsigned int)v42 >= (unsigned int)v12 )
        break;
      if ( (unsigned __int64)v40 >= v38 )
        ++v39;
      v30 = &v40[v39];
      if ( (unsigned __int64)&v40[v39] > v13 )
        goto LABEL_384;
      v35 = 0xCF1BBCDCBFA56300LL * v45;
      v53 = (0xCF1BBCDCBFA56300LL * v45) >> v33;
      v38 += (unsigned __int64)((unsigned __int64)v40 >= v38) << 8;
      LODWORD(v36) = *(_DWORD *)(v17 + ((v53 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      LOBYTE(v37) = v53 ^ v36;
      v31 = v40;
    }
    v65 = (char *)(v31 + 4);
    v66 = (unsigned __int16 *)(v51 + 4);
    if ( v392 <= (unsigned __int64)(v31 + 4) )
    {
      v68 = (unsigned __int16 *)(v31 + 4);
      goto LABEL_56;
    }
    if ( *(_QWORD *)v66 == *(_QWORD *)v65 )
    {
      v67 = 0;
      v66 = (unsigned __int16 *)(v11 + 12 + v42);
      v68 = (unsigned __int16 *)(v31 + 12);
      while ( (unsigned __int64)v68 < v392 )
      {
        v70 = *(_QWORD *)v66;
        v66 += 4;
        v69 = v70;
        v72 = *(_QWORD *)v68;
        v68 += 4;
        v71 = v72;
        v67 += 8;
        if ( v69 != v72 )
        {
          v73 = v67 + (__clz(__rbit64(v71 ^ v69)) >> 3);
          goto LABEL_76;
        }
      }
LABEL_56:
      if ( (unsigned __int64)v68 < v426 - 3 && *(_DWORD *)v66 == *(_DWORD *)v68 )
      {
        v66 += 2;
        v68 += 2;
      }
      if ( (unsigned __int64)v68 < v426 - 1 && *v66 == *v68 )
      {
        ++v66;
        ++v68;
      }
      if ( (unsigned __int64)v68 < v426 && *(unsigned __int8 *)v66 == *(unsigned __int8 *)v68 )
        v68 = (unsigned __int16 *)((char *)v68 + 1);
      v73 = (char *)v68 - v65;
    }
    else
    {
      v73 = __clz(__rbit64(*(_QWORD *)v65 ^ *(_QWORD *)v66)) >> 3;
    }
LABEL_76:
    v82 = v73 + 4;
    if ( v31 <= v5 || (unsigned int)v42 <= (unsigned int)v12 )
    {
      v92 = v19;
      v59 = v31;
    }
    else
    {
      v89 = v31 - 1;
      v90 = (unsigned __int8 *)(v11 - 1 + v42);
      while ( *v89 == *v90 )
      {
        ++v82;
        v91 = v89 - 1;
        if ( v89 > v5 )
        {
          --v89;
          v50 = (unsigned __int64)v90-- > v428;
          if ( v50 )
            continue;
        }
        v92 = v19;
        v59 = v91 + 1;
        goto LABEL_85;
      }
      v92 = v19;
      v59 = v89 + 1;
    }
LABEL_85:
    v93 = v59 - v5;
    v94 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v59 > v408 )
    {
      sub_1004DD840(v94, v5, v59);
      v33 = v417;
      v32 = v404;
      v19 = v422;
      v18 = v423;
      v17 = v424;
      v13 = v425;
      a2 = v427;
      goto LABEL_87;
    }
    *v94 = *(_OWORD *)v5;
    v96 = *(_QWORD *)(a2 + 24);
    if ( (unsigned __int64)v93 <= 0x10 )
    {
      *(_QWORD *)(a2 + 24) = v96 + v93;
      v63 = *(_QWORD *)(a2 + 8);
      v19 = v92;
    }
    else
    {
      *(_OWORD *)(v96 + 16) = *((_OWORD *)v5 + 1);
      v19 = v92;
      if ( v93 >= 33 )
      {
        v97 = v96 + v93;
        v98 = (_OWORD *)(v96 + 32);
        v99 = (__int128 *)(v5 + 48);
        do
        {
          *v98 = *(v99 - 1);
          v100 = *v99;
          v99 += 2;
          v98[1] = v100;
          v98 += 2;
        }
        while ( (unsigned __int64)v98 < v97 );
      }
LABEL_87:
      *(_QWORD *)(a2 + 24) += v93;
      v63 = *(_QWORD *)(a2 + 8);
      if ( (unsigned __int64)v93 >= 0x10000 )
      {
        v95 = (unsigned __int64)(v63 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v95;
      }
    }
    v87 = (unsigned int)((_DWORD)v31 - v51);
LABEL_110:
    *(_WORD *)(v63 + 4) = v93;
    *(_DWORD *)v63 = v87 + 3;
    v86 = v82 - 3;
    v14 = v15;
    v15 = v87;
    if ( (unsigned __int64)(v82 - 3) >> 16 )
      goto LABEL_74;
LABEL_111:
    *(_WORD *)(v63 + 6) = v86;
    *(_QWORD *)(a2 + 8) = v63 + 8;
    v31 = &v59[v82];
    if ( (unsigned __int64)&v59[v82] <= v13 )
    {
      *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)(v11 + 2 + v43)) >> v32)) = v43 + 2;
      *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)(v31 - 2)) >> v32)) = (_DWORD)v31 - 2 - v11;
      while ( 1 )
      {
        v109 = v14;
        v14 = v15;
        v110 = (unsigned int)((_DWORD)v31 - v11 - v109);
        v111 = v400;
        if ( (unsigned int)v110 >= (unsigned int)v12 )
          v111 = v11;
        if ( (unsigned int)(v110 - v12) > 0xFFFFFFFC )
          break;
        v112 = (_DWORD *)(v111 + v110);
        if ( *v112 != *(_DWORD *)v31 )
          break;
        if ( (unsigned int)v110 >= (unsigned int)v12 )
          v113 = v426;
        else
          v113 = v421;
        v114 = sub_1004ECFC8(v31 + 4, v112 + 1, v426, v113, v428);
        a2 = v427;
        v115 = v114;
        v116 = *(_OWORD **)(v427 + 24);
        if ( (unsigned __int64)v31 <= v408 )
        {
          *v116 = *(_OWORD *)v31;
        }
        else
        {
          sub_1004DD840(v116, v31, v31);
          a2 = v427;
        }
        v13 = v425;
        v32 = v404;
        v117 = *(_QWORD *)(a2 + 8);
        *(_WORD *)(v117 + 4) = 0;
        *(_DWORD *)v117 = 1;
        v18 = v423;
        v17 = v424;
        v19 = v422;
        v33 = v417;
        if ( (unsigned __int64)(v115 + 1) >= 0x10000 )
        {
          v118 = (unsigned __int64)(v117 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v118;
        }
        *(_WORD *)(v117 + 6) = v115 + 1;
        *(_QWORD *)(a2 + 8) = v117 + 8;
        *(_DWORD *)(v7 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)v31) >> v404)) = (_DWORD)v31 - v11;
        v31 += v115 + 4;
        v15 = v109;
        v108 = v14;
        if ( (unsigned __int64)v31 > v425 )
          goto LABEL_129;
      }
      v108 = v109;
      v109 = v15;
    }
    else
    {
      v108 = v14;
      v109 = v15;
    }
LABEL_129:
    v34 = v412;
    v30 = &v31[v412];
    v5 = v31;
    v15 = v109;
    v14 = v108;
  }
  while ( (unsigned __int64)&v31[v412] <= v13 );
LABEL_385:
  *a3 = v109;
  a3[1] = v108;
  return v426 - (_QWORD)v31;
}
