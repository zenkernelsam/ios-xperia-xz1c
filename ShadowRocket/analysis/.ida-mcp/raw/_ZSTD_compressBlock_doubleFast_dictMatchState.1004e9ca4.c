// _ZSTD_compressBlock_doubleFast_dictMatchState @ 0x1004e9ca4
unsigned __int64 __fastcall ZSTD_compressBlock_doubleFast_dictMatchState(
        __int64 a1,
        __int64 a2,
        unsigned int *a3,
        unsigned __int8 *a4,
        __int64 a5)
{
  unsigned __int8 *v5; // x24
  int v7; // w13
  int v8; // w9
  int v9; // w8
  __int64 v10; // x23
  unsigned __int64 v11; // x28
  int v12; // w10
  unsigned int v13; // w11
  unsigned int v14; // w12
  unsigned int v15; // w14
  unsigned int v16; // w10
  __int64 v18; // x4
  __int64 v19; // x22
  __int64 v20; // x25
  __int64 *v21; // x10
  __int64 v22; // x17
  __int64 v23; // x1
  __int64 v24; // x12
  unsigned __int64 v25; // x15
  unsigned int v26; // w11
  unsigned int v27; // w10
  int v28; // w12
  int v29; // w14
  unsigned __int64 v30; // x14
  unsigned __int64 v36; // x14
  unsigned __int8 *v39; // x27
  __int64 v40; // x12
  unsigned __int64 v41; // x8
  unsigned __int64 v42; // x16
  unsigned __int64 v43; // x9
  unsigned __int64 v44; // x14
  unsigned __int64 v45; // x10
  unsigned __int64 v46; // x13
  unsigned __int64 v47; // x11
  unsigned __int64 v48; // x17
  int v49; // w5
  __int64 v50; // x8
  __int64 v51; // x19
  int v52; // w20
  __int64 v53; // x9
  _DWORD *v54; // x15
  unsigned __int8 *v55; // x26
  int v56; // w20
  unsigned __int64 v57; // x3
  __int64 v58; // x27
  __int64 v59; // x19
  _OWORD *v60; // x0
  __int64 v61; // x8
  unsigned __int64 v62; // x9
  __int64 v63; // x9
  char *v64; // x10
  unsigned __int16 *v65; // x12
  __int64 v66; // x13
  unsigned __int16 *v67; // x11
  __int64 v68; // x14
  __int64 v69; // t1
  __int64 v70; // x15
  __int64 v71; // t1
  unsigned __int64 v72; // x10
  unsigned __int64 v73; // x26
  bool v74; // cc
  unsigned __int64 v75; // x15
  __int64 v76; // x10
  unsigned __int64 v77; // x9
  unsigned __int64 v78; // x12
  __int64 v79; // x8
  unsigned __int64 v80; // x11
  __int64 v81; // x9
  char *v82; // x10
  unsigned __int16 *v83; // x12
  __int64 v84; // x13
  unsigned __int16 *v85; // x11
  __int64 v86; // x14
  __int64 v87; // t1
  __int64 v88; // x15
  __int64 v89; // t1
  unsigned __int64 v90; // x10
  unsigned __int64 v91; // x8
  __int64 v95; // x9
  unsigned __int64 v96; // x8
  _OWORD *v97; // x9
  __int128 *v98; // x10
  __int128 v99; // t1
  unsigned __int64 v100; // x22
  char *v102; // x0
  unsigned __int16 *v103; // x1
  unsigned __int64 v104; // x22
  __int64 v105; // x0
  __int64 v106; // x28
  __int64 v107; // x13
  unsigned __int8 *v108; // x9
  unsigned __int8 *v109; // x8
  unsigned __int8 *v110; // x10
  _QWORD *v111; // x8
  __int64 v112; // x0
  unsigned __int8 *v113; // x8
  __int16 v114; // w9
  unsigned __int64 v115; // x10
  __int64 v116; // x9
  unsigned __int16 *v117; // x8
  __int64 v118; // x10
  __int64 v119; // t1
  __int64 v120; // x11
  __int64 v121; // t1
  unsigned __int64 v122; // x8
  unsigned __int8 *v123; // x8
  _QWORD *v124; // x8
  unsigned __int8 *v125; // x8
  unsigned __int8 *v126; // x8
  unsigned __int8 *v127; // x8
  __int64 v128; // x19
  _OWORD *v129; // x0
  int v130; // w20
  __int64 v131; // x22
  __int64 v132; // x9
  unsigned __int64 v133; // x8
  _OWORD *v134; // x9
  __int128 *v135; // x10
  __int128 v136; // t1
  __int64 v137; // x9
  __int64 v138; // x0
  __int64 v139; // x19
  int v140; // w20
  __int64 v141; // x8
  __int64 v142; // x9
  _DWORD *v143; // x9
  unsigned __int64 v144; // x3
  __int64 v145; // x26
  _OWORD *v146; // x0
  __int64 v147; // x8
  __int64 v148; // x9
  unsigned __int64 v149; // x10
  unsigned __int64 v150; // x9
  unsigned __int64 v151; // x14
  unsigned __int64 v154; // x14
  unsigned __int8 *v157; // x27
  __int64 v158; // x12
  unsigned __int64 v159; // x8
  unsigned __int64 v160; // x16
  unsigned __int64 v161; // x9
  unsigned __int64 v162; // x14
  unsigned __int64 v163; // x10
  unsigned __int64 v164; // x13
  unsigned __int64 v165; // x11
  unsigned __int64 v166; // x17
  int v167; // w5
  __int64 v168; // x8
  __int64 v169; // x19
  int v170; // w20
  __int64 v171; // x9
  _DWORD *v172; // x15
  unsigned __int8 *v173; // x26
  int v174; // w20
  unsigned __int64 v175; // x3
  __int64 v176; // x27
  __int64 v177; // x19
  _OWORD *v178; // x0
  __int64 v179; // x8
  unsigned __int64 v180; // x9
  __int64 v181; // x9
  char *v182; // x10
  unsigned __int16 *v183; // x12
  __int64 v184; // x13
  unsigned __int16 *v185; // x11
  __int64 v186; // x14
  __int64 v187; // t1
  __int64 v188; // x15
  __int64 v189; // t1
  unsigned __int64 v190; // x10
  unsigned __int64 v191; // x26
  unsigned __int64 v193; // x15
  __int64 v194; // x10
  unsigned __int64 v195; // x9
  unsigned __int64 v196; // x12
  __int64 v197; // x8
  unsigned __int64 v198; // x11
  __int64 v199; // x9
  char *v200; // x10
  unsigned __int16 *v201; // x12
  __int64 v202; // x13
  unsigned __int16 *v203; // x11
  __int64 v204; // x14
  __int64 v205; // t1
  __int64 v206; // x15
  __int64 v207; // t1
  unsigned __int64 v208; // x10
  unsigned __int64 v209; // x8
  __int64 v213; // x9
  unsigned __int64 v214; // x8
  _OWORD *v215; // x9
  __int128 *v216; // x10
  __int128 v217; // t1
  unsigned __int64 v218; // x22
  char *v220; // x0
  unsigned __int16 *v221; // x1
  unsigned __int64 v222; // x22
  __int64 v223; // x0
  __int64 v224; // x28
  __int64 v225; // x13
  unsigned __int8 *v226; // x9
  unsigned __int8 *v227; // x8
  unsigned __int8 *v228; // x10
  _QWORD *v229; // x8
  __int64 v230; // x0
  unsigned __int8 *v231; // x8
  __int16 v232; // w9
  unsigned __int64 v233; // x10
  __int64 v234; // x9
  unsigned __int16 *v235; // x8
  __int64 v236; // x10
  __int64 v237; // t1
  __int64 v238; // x11
  __int64 v239; // t1
  unsigned __int64 v240; // x8
  unsigned __int8 *v241; // x8
  _QWORD *v242; // x8
  unsigned __int8 *v243; // x8
  unsigned __int8 *v244; // x8
  unsigned __int8 *v245; // x8
  __int64 v246; // x19
  _OWORD *v247; // x0
  int v248; // w20
  __int64 v249; // x22
  __int64 v250; // x9
  unsigned __int64 v251; // x8
  _OWORD *v252; // x9
  __int128 *v253; // x10
  __int128 v254; // t1
  __int64 v255; // x9
  __int64 v256; // x0
  __int64 v257; // x19
  int v258; // w20
  __int64 v259; // x8
  __int64 v260; // x9
  _DWORD *v261; // x9
  unsigned __int64 v262; // x3
  __int64 v263; // x26
  _OWORD *v264; // x0
  __int64 v265; // x8
  __int64 v266; // x9
  unsigned __int64 v267; // x10
  unsigned __int64 v268; // x9
  unsigned __int64 v269; // x14
  unsigned __int64 v272; // x14
  unsigned __int8 *v275; // x27
  __int64 v276; // x12
  unsigned __int64 v277; // x8
  unsigned __int64 v278; // x16
  unsigned __int64 v279; // x9
  unsigned __int64 v280; // x14
  unsigned __int64 v281; // x10
  unsigned __int64 v282; // x13
  unsigned __int64 v283; // x11
  unsigned __int64 v284; // x17
  int v285; // w5
  __int64 v286; // x8
  __int64 v287; // x19
  int v288; // w20
  __int64 v289; // x9
  _DWORD *v290; // x15
  unsigned __int8 *v291; // x26
  int v292; // w20
  unsigned __int64 v293; // x3
  __int64 v294; // x27
  __int64 v295; // x19
  _OWORD *v296; // x0
  __int64 v297; // x8
  unsigned __int64 v298; // x9
  __int64 v299; // x9
  char *v300; // x10
  unsigned __int16 *v301; // x12
  __int64 v302; // x13
  unsigned __int16 *v303; // x11
  __int64 v304; // x14
  __int64 v305; // t1
  __int64 v306; // x15
  __int64 v307; // t1
  unsigned __int64 v308; // x10
  unsigned __int64 v309; // x26
  unsigned __int64 v311; // x15
  __int64 v312; // x10
  unsigned __int64 v313; // x9
  unsigned __int64 v314; // x12
  __int64 v315; // x8
  unsigned __int64 v316; // x11
  __int64 v317; // x9
  char *v318; // x10
  unsigned __int16 *v319; // x12
  __int64 v320; // x13
  unsigned __int16 *v321; // x11
  __int64 v322; // x14
  __int64 v323; // t1
  __int64 v324; // x15
  __int64 v325; // t1
  unsigned __int64 v326; // x10
  unsigned __int64 v327; // x8
  __int64 v331; // x9
  unsigned __int64 v332; // x8
  _OWORD *v333; // x9
  __int128 *v334; // x10
  __int128 v335; // t1
  unsigned __int64 v336; // x22
  char *v338; // x0
  unsigned __int16 *v339; // x1
  unsigned __int64 v340; // x22
  __int64 v341; // x0
  __int64 v342; // x28
  __int64 v343; // x13
  unsigned __int8 *v344; // x9
  unsigned __int8 *v345; // x8
  unsigned __int8 *v346; // x10
  _QWORD *v347; // x8
  __int64 v348; // x0
  unsigned __int8 *v349; // x8
  __int16 v350; // w9
  unsigned __int64 v351; // x10
  __int64 v352; // x9
  unsigned __int16 *v353; // x8
  __int64 v354; // x10
  __int64 v355; // t1
  __int64 v356; // x11
  __int64 v357; // t1
  unsigned __int64 v358; // x8
  unsigned __int8 *v359; // x8
  _QWORD *v360; // x8
  unsigned __int8 *v361; // x8
  unsigned __int8 *v362; // x8
  unsigned __int8 *v363; // x8
  __int64 v364; // x19
  _OWORD *v365; // x0
  int v366; // w20
  __int64 v367; // x22
  __int64 v368; // x9
  unsigned __int64 v369; // x8
  _OWORD *v370; // x9
  __int128 *v371; // x10
  __int128 v372; // t1
  __int64 v373; // x9
  __int64 v374; // x0
  __int64 v375; // x19
  int v376; // w20
  __int64 v377; // x8
  __int64 v378; // x9
  _DWORD *v379; // x9
  unsigned __int64 v380; // x3
  __int64 v381; // x26
  _OWORD *v382; // x0
  __int64 v383; // x8
  __int64 v384; // x9
  unsigned __int64 v385; // x10
  unsigned __int64 v386; // x9
  unsigned __int64 v387; // x14
  unsigned __int64 v390; // x14
  unsigned __int8 *v393; // x27
  __int64 v394; // x12
  unsigned __int64 v395; // x8
  unsigned __int64 v396; // x16
  unsigned int v397; // w9
  unsigned __int64 v398; // x14
  unsigned int v399; // w10
  unsigned __int64 v400; // x13
  unsigned __int64 v401; // x11
  unsigned int v402; // w17
  int v403; // w5
  __int64 v404; // x8
  __int64 v405; // x19
  int v406; // w20
  __int64 v407; // x9
  _DWORD *v408; // x15
  unsigned __int8 *v409; // x26
  int v410; // w20
  unsigned __int64 v411; // x3
  __int64 v412; // x27
  __int64 v413; // x19
  _OWORD *v414; // x0
  __int64 v415; // x8
  unsigned __int64 v416; // x9
  __int64 v417; // x9
  char *v418; // x10
  unsigned __int16 *v419; // x12
  __int64 v420; // x13
  unsigned __int16 *v421; // x11
  __int64 v422; // x14
  __int64 v423; // t1
  __int64 v424; // x15
  __int64 v425; // t1
  unsigned __int64 v426; // x10
  unsigned __int64 v427; // x26
  unsigned __int64 v429; // x15
  __int64 v430; // x10
  unsigned __int64 v431; // x9
  unsigned __int64 v432; // x12
  __int64 v433; // x8
  unsigned __int64 v434; // x11
  __int64 v435; // x9
  char *v436; // x10
  unsigned __int16 *v437; // x12
  __int64 v438; // x13
  unsigned __int16 *v439; // x11
  __int64 v440; // x14
  __int64 v441; // t1
  __int64 v442; // x15
  __int64 v443; // t1
  unsigned __int64 v444; // x10
  unsigned __int64 v445; // x8
  __int64 v449; // x9
  unsigned __int64 v450; // x8
  _OWORD *v451; // x9
  __int128 *v452; // x10
  __int128 v453; // t1
  unsigned __int64 v454; // x22
  char *v456; // x0
  unsigned __int16 *v457; // x1
  unsigned __int64 v458; // x22
  __int64 v459; // x0
  __int64 v460; // x28
  __int64 v461; // x13
  unsigned __int8 *v462; // x9
  unsigned __int8 *v463; // x8
  unsigned __int8 *v464; // x10
  _QWORD *v465; // x8
  __int64 v466; // x0
  unsigned __int8 *v467; // x8
  __int16 v468; // w9
  unsigned __int64 v469; // x10
  __int64 v470; // x9
  unsigned __int16 *v471; // x8
  __int64 v472; // x10
  __int64 v473; // t1
  __int64 v474; // x11
  __int64 v475; // t1
  unsigned __int64 v476; // x8
  unsigned __int8 *v477; // x8
  _QWORD *v478; // x8
  unsigned __int8 *v479; // x8
  unsigned __int8 *v480; // x8
  unsigned __int8 *v481; // x8
  __int64 v482; // x19
  _OWORD *v483; // x0
  int v484; // w20
  __int64 v485; // x22
  __int64 v486; // x9
  unsigned __int64 v487; // x8
  _OWORD *v488; // x9
  __int128 *v489; // x10
  __int128 v490; // t1
  __int64 v491; // x0
  __int64 v492; // x19
  int v493; // w20
  __int64 v494; // x8
  __int64 v495; // x9
  _DWORD *v496; // x9
  unsigned __int64 v497; // x3
  __int64 v498; // x26
  _OWORD *v499; // x0
  __int64 v500; // x8
  unsigned __int64 v501; // x10
  unsigned __int64 v502; // x9
  __int64 v504; // [xsp+8h] [xbp-128h]
  __int64 v505; // [xsp+8h] [xbp-128h]
  __int64 v506; // [xsp+8h] [xbp-128h]
  __int64 v507; // [xsp+8h] [xbp-128h]
  __int64 v508; // [xsp+10h] [xbp-120h]
  __int64 v509; // [xsp+10h] [xbp-120h]
  __int64 v510; // [xsp+10h] [xbp-120h]
  __int64 v511; // [xsp+10h] [xbp-120h]
  __int64 v512; // [xsp+18h] [xbp-118h]
  __int64 v513; // [xsp+18h] [xbp-118h]
  __int64 v514; // [xsp+18h] [xbp-118h]
  __int64 v515; // [xsp+18h] [xbp-118h]
  unsigned __int64 v516; // [xsp+20h] [xbp-110h]
  unsigned __int64 v517; // [xsp+20h] [xbp-110h]
  unsigned __int64 v518; // [xsp+20h] [xbp-110h]
  unsigned __int64 v519; // [xsp+20h] [xbp-110h]
  unsigned __int64 v520; // [xsp+28h] [xbp-108h]
  unsigned __int64 v521; // [xsp+28h] [xbp-108h]
  unsigned __int64 v522; // [xsp+28h] [xbp-108h]
  unsigned __int64 v523; // [xsp+28h] [xbp-108h]
  unsigned int *v524; // [xsp+30h] [xbp-100h]
  unsigned __int64 v525; // [xsp+38h] [xbp-F8h]
  unsigned __int64 v526; // [xsp+38h] [xbp-F8h]
  unsigned __int64 v527; // [xsp+38h] [xbp-F8h]
  unsigned __int64 v528; // [xsp+38h] [xbp-F8h]
  unsigned __int64 v529; // [xsp+40h] [xbp-F0h]
  char v530; // [xsp+48h] [xbp-E8h]
  char v531; // [xsp+48h] [xbp-E8h]
  char v532; // [xsp+48h] [xbp-E8h]
  char v533; // [xsp+48h] [xbp-E8h]
  char v534; // [xsp+50h] [xbp-E0h]
  char v535; // [xsp+50h] [xbp-E0h]
  char v536; // [xsp+50h] [xbp-E0h]
  char v537; // [xsp+50h] [xbp-E0h]
  unsigned __int64 v538; // [xsp+58h] [xbp-D8h]
  __int64 v539; // [xsp+68h] [xbp-C8h]
  unsigned __int64 v540; // [xsp+70h] [xbp-C0h]
  unsigned __int64 v541; // [xsp+70h] [xbp-C0h]
  unsigned __int64 v542; // [xsp+70h] [xbp-C0h]
  unsigned __int64 v543; // [xsp+70h] [xbp-C0h]
  __int64 v544; // [xsp+78h] [xbp-B8h]
  char v545; // [xsp+80h] [xbp-B0h]
  char v546; // [xsp+80h] [xbp-B0h]
  char v547; // [xsp+80h] [xbp-B0h]
  char v548; // [xsp+80h] [xbp-B0h]
  unsigned int v549; // [xsp+8Ch] [xbp-A4h]
  char v550; // [xsp+90h] [xbp-A0h]
  char v551; // [xsp+90h] [xbp-A0h]
  char v552; // [xsp+90h] [xbp-A0h]
  char v553; // [xsp+90h] [xbp-A0h]
  __int64 v554; // [xsp+98h] [xbp-98h]
  __int64 v555; // [xsp+A0h] [xbp-90h]
  unsigned __int64 v556; // [xsp+A8h] [xbp-88h]
  int v557; // [xsp+B0h] [xbp-80h]
  __int64 v558; // [xsp+B8h] [xbp-78h]
  __int64 v559; // [xsp+C0h] [xbp-70h]
  unsigned __int64 v560; // [xsp+C8h] [xbp-68h]
  unsigned __int64 v561; // [xsp+D0h] [xbp-60h]

  v5 = a4;
  v7 = *(_DWORD *)(a1 + 272);
  v8 = *(_DWORD *)(a1 + 264);
  v558 = *(_QWORD *)(a1 + 128);
  v559 = *(_QWORD *)(a1 + 112);
  v9 = *(_DWORD *)(a1 + 260);
  v10 = *(_QWORD *)(a1 + 8);
  v11 = (unsigned __int64)&a4[a5];
  v12 = (_DWORD)a4 + a5 - v10;
  v13 = 1 << *(_DWORD *)(a1 + 256);
  v14 = *(_DWORD *)(a1 + 24);
  v15 = v12 - v14;
  v16 = v12 - v13;
  if ( v15 > v13 && *(_DWORD *)(a1 + 40) == 0 )
    v18 = v16;
  else
    v18 = v14;
  v560 = v11 - 8;
  v20 = *a3;
  v19 = a3[1];
  v21 = *(__int64 **)(a1 + 248);
  v22 = v21[14];
  v23 = v21[16];
  v25 = *v21;
  v24 = v21[1];
  v539 = *((unsigned int *)v21 + 6);
  v529 = v24 + v539;
  v555 = v24;
  v549 = v18 + v24 - *v21;
  v26 = *((_DWORD *)v21 + 66);
  v27 = *((_DWORD *)v21 + 65);
  v561 = v10 + v18;
  v556 = v25;
  v28 = (_DWORD)a4 - (v24 + v539) - (v10 + v18) + v25;
  v29 = *(_DWORD *)(a1 + 296);
  v538 = v11;
  v557 = v18;
  v554 = v22;
  v544 = v23;
  if ( v7 == 5 )
  {
    if ( v29 )
    {
      if ( v26 <= 0x3D )
      {
        v269 = 0;
        do
        {
          _X16 = v22 + v269;
          __asm { PRFM            #2, [X16] }
          v269 += 64LL;
        }
        while ( v269 < 4LL << v26 );
      }
      if ( v27 <= 0x3D )
      {
        v272 = 0;
        do
        {
          _X15 = v23 + v272;
          __asm { PRFM            #2, [X15] }
          v272 += 64LL;
        }
        while ( v272 < 4LL << v27 );
      }
    }
    if ( v28 )
      v275 = a4;
    else
      v275 = a4 + 1;
    if ( (unsigned __int64)v275 >= v560 )
      goto LABEL_755;
    v552 = 64 - v8;
    v547 = 64 - v9;
    v532 = 56 - v27;
    v536 = 56 - v26;
    v542 = v11 - 32;
    v524 = a3;
    v527 = v11 - 7;
    v518 = v11 - 1;
    v522 = v11 - 3;
    v510 = v10 + 16;
    v514 = v10 - 1;
    v506 = v555 - 1;
    while ( 1 )
    {
      v276 = *(_QWORD *)v275;
      v277 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)v275;
      v278 = v277 >> v552;
      v279 = 0xCF1BBCDCBB000000LL * *(_QWORD *)v275;
      v280 = v277 >> v536;
      v281 = v279 >> v532;
      v282 = *(unsigned int *)(v22 + ((v277 >> v536 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v283 = *(unsigned int *)(v23 + ((v279 >> v532 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v284 = v279 >> v547;
      v285 = (_DWORD)v275 - v10;
      v286 = *(unsigned int *)(v559 + 4 * (v277 >> v552));
      v287 = *(unsigned int *)(v558 + 4 * (v279 >> v547));
      v288 = (_DWORD)v275 - v10 + 1;
      v289 = (unsigned int)(v288 - v20);
      v290 = (_DWORD *)(v555 + (unsigned int)v289 - v549);
      if ( (unsigned int)v289 >= (unsigned int)v18 )
        v290 = (_DWORD *)(v10 + v289);
      *(_DWORD *)(v558 + 4 * v284) = v285;
      *(_DWORD *)(v559 + 4 * v278) = v285;
      if ( (unsigned int)(v289 - v18) <= 0xFFFFFFFC )
      {
        v291 = v275 + 1;
        if ( *v290 == *(_DWORD *)(v275 + 1) )
          break;
      }
      if ( (unsigned int)v286 >= (unsigned int)v18 )
      {
        v299 = v10 + v286;
        if ( *(_QWORD *)(v10 + v286) == v276 )
        {
          v300 = (char *)(v275 + 8);
          v301 = (unsigned __int16 *)(v299 + 8);
          if ( v527 > (unsigned __int64)(v275 + 8) )
          {
            if ( *(_QWORD *)v301 == *(_QWORD *)v300 )
            {
              v302 = 0;
              v301 = (unsigned __int16 *)(v510 + v286);
              v303 = (unsigned __int16 *)(v275 + 16);
              while ( (unsigned __int64)v303 < v527 )
              {
                v305 = *(_QWORD *)v301;
                v301 += 4;
                v304 = v305;
                v307 = *(_QWORD *)v303;
                v303 += 4;
                v306 = v307;
                v302 += 8;
                if ( v304 != v307 )
                {
                  v308 = v302 + (__clz(__rbit64(v306 ^ v304)) >> 3);
                  goto LABEL_492;
                }
              }
              v11 = v538;
LABEL_482:
              if ( (unsigned __int64)v303 < v522 && *(_DWORD *)v301 == *(_DWORD *)v303 )
              {
                v301 += 2;
                v303 += 2;
              }
              if ( (unsigned __int64)v303 < v518 && *v301 == *v303 )
              {
                ++v301;
                ++v303;
              }
              if ( (unsigned __int64)v303 < v11 && *(unsigned __int8 *)v301 == *(unsigned __int8 *)v303 )
                v303 = (unsigned __int16 *)((char *)v303 + 1);
              v308 = (char *)v303 - v300;
            }
            else
            {
              v308 = __clz(__rbit64(*(_QWORD *)v300 ^ *(_QWORD *)v301)) >> 3;
            }
LABEL_492:
            v342 = v308 + 8;
            v343 = (unsigned int)((_DWORD)v275 - v299);
            if ( v275 > v5 && (unsigned int)v286 > (unsigned int)v18 )
            {
              v344 = v275 - 1;
              v359 = (unsigned __int8 *)(v514 + v286);
              while ( *v344 == *v359 )
              {
                ++v342;
                v346 = v344 - 1;
                if ( v344 > v5 )
                {
                  --v344;
                  v74 = (unsigned __int64)v359-- > v561;
                  if ( v74 )
                    continue;
                }
                goto LABEL_524;
              }
              goto LABEL_533;
            }
            goto LABEL_525;
          }
          v303 = (unsigned __int16 *)(v275 + 8);
          goto LABEL_482;
        }
      }
      v309 = v282 >> 8;
      if ( (unsigned __int8)v280 == (unsigned __int8)v282 && (unsigned int)v309 > (unsigned int)v539 )
      {
        v347 = (_QWORD *)(v555 + (v282 >> 8));
        if ( *v347 == v276 )
        {
          v348 = sub_1004ECFC8(v275 + 8, v347 + 1, v11, v556, v561);
          v285 = (_DWORD)v275 - v10;
          v342 = v348 + 8;
          v343 = (_DWORD)v275 - (_DWORD)v10 - v549 - (unsigned int)v309;
          if ( v275 > v5 )
          {
            v344 = v275 - 1;
            v349 = (unsigned __int8 *)(v506 + v309);
            LODWORD(v18) = v557;
            while ( *v344 == *v349 )
            {
              ++v342;
              v346 = v344 - 1;
              if ( v344 > v5 )
              {
                --v344;
                v74 = (unsigned __int64)v349-- > v529;
                if ( v74 )
                  continue;
              }
              goto LABEL_524;
            }
            goto LABEL_533;
          }
LABEL_460:
          v291 = v275;
          LODWORD(v18) = v557;
LABEL_534:
          v364 = v291 - v5;
          v365 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v291 > v542 )
          {
            v366 = v285;
            v367 = v343;
            sub_1004DD840(v365, v5, v291);
            v343 = v367;
            goto LABEL_536;
          }
          *v365 = *(_OWORD *)v5;
          v368 = *(_QWORD *)(a2 + 24);
          if ( (unsigned __int64)v364 <= 0x10 )
          {
            *(_QWORD *)(a2 + 24) = v368 + v364;
            v297 = *(_QWORD *)(a2 + 8);
          }
          else
          {
            v366 = v285;
            *(_OWORD *)(v368 + 16) = *((_OWORD *)v5 + 1);
            if ( v364 >= 33 )
            {
              v369 = v368 + v364;
              v370 = (_OWORD *)(v368 + 32);
              v371 = (__int128 *)(v5 + 48);
              do
              {
                *v370 = *(v371 - 1);
                v372 = *v371;
                v371 += 2;
                v370[1] = v372;
                v370 += 2;
              }
              while ( (unsigned __int64)v370 < v369 );
            }
LABEL_536:
            *(_QWORD *)(a2 + 24) += v364;
            v297 = *(_QWORD *)(a2 + 8);
            if ( (unsigned __int64)v364 >= 0x10000 )
            {
              v386 = (unsigned __int64)(v297 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 1;
              *(_DWORD *)(a2 + 76) = v386;
            }
            LODWORD(v18) = v557;
            v285 = v366;
          }
          *(_WORD *)(v297 + 4) = v364;
          *(_DWORD *)v297 = v343 + 3;
          v350 = v342 - 3;
          v19 = v20;
          v20 = v343;
          if ( (unsigned __int64)(v342 - 3) < 0x10000 )
          {
LABEL_546:
            *(_WORD *)(v297 + 6) = v350;
            *(_QWORD *)(a2 + 8) = v297 + 8;
            v5 = &v291[v342];
            if ( (unsigned __int64)&v291[v342] <= v560 )
            {
              v373 = *(_QWORD *)(v10 + (unsigned int)(v285 + 2));
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * v373) >> v552)) = v285 + 2;
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v552)) = (_DWORD)v5 - 2 - v10;
              *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBB000000LL * v373) >> v547)) = v285 + 2;
              *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)(v5 - 1)) >> v547)) = (_DWORD)v5 - 1 - v10;
              v374 = v20;
              v375 = v19;
              v11 = v538;
              while ( 1 )
              {
                v20 = v375;
                v375 = v374;
                v376 = (_DWORD)v5 - v10;
                v377 = (unsigned int)((_DWORD)v5 - v10 - v20);
                v378 = v555 - v549;
                if ( (unsigned int)v377 >= (unsigned int)v18 )
                  v378 = v10;
                if ( (unsigned int)(v377 - v18) > 0xFFFFFFFC )
                  break;
                v379 = (_DWORD *)(v378 + v377);
                if ( *v379 != *(_DWORD *)v5 )
                  break;
                if ( (unsigned int)v377 >= (unsigned int)v18 )
                  v380 = v538;
                else
                  v380 = v556;
                v381 = sub_1004ECFC8(v5 + 4, v379 + 1, v538, v380, v561);
                v382 = *(_OWORD **)(a2 + 24);
                if ( (unsigned __int64)v5 <= v542 )
                  *v382 = *(_OWORD *)v5;
                else
                  sub_1004DD840(v382, v5, v5);
                v383 = *(_QWORD *)(a2 + 8);
                *(_WORD *)(v383 + 4) = 0;
                *(_DWORD *)v383 = 1;
                LODWORD(v18) = v557;
                if ( (unsigned __int64)(v381 + 1) >= 0x10000 )
                {
                  v385 = (unsigned __int64)(v383 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 2;
                  *(_DWORD *)(a2 + 76) = v385;
                }
                *(_WORD *)(v383 + 6) = v381 + 1;
                v384 = *(_QWORD *)v5;
                *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBB000000LL * *(_QWORD *)v5) >> v547)) = v376;
                *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * v384) >> v552)) = v376;
                v5 += v381 + 4;
                *(_QWORD *)(a2 + 8) = v383 + 8;
                v374 = v20;
                v19 = v375;
                v275 = v5;
                if ( (unsigned __int64)v5 > v560 )
                  goto LABEL_564;
              }
              v19 = v20;
              v20 = v374;
              v275 = v5;
            }
            else
            {
              v275 = &v291[v342];
              v11 = v538;
            }
            goto LABEL_564;
          }
LABEL_459:
          v351 = (unsigned __int64)(v297 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v351;
          v20 = v343;
          goto LABEL_546;
        }
      }
      if ( (unsigned int)v287 <= (unsigned int)v18 )
      {
        v327 = v283 >> 8;
        if ( (unsigned __int8)v281 == (unsigned __int8)v283 && (unsigned int)v327 > (unsigned int)v539 )
        {
          v311 = v555 + v327;
          if ( *(_DWORD *)(v555 + v327) == *(_DWORD *)v275 )
          {
            LODWORD(v287) = v327 + v549;
LABEL_419:
            v291 = v275 + 1;
            v312 = *(_QWORD *)(v275 + 1);
            v313 = (0xCF1BBCDCB7A56463LL * v312) >> v552;
            v314 = (0xCF1BBCDCB7A56463LL * v312) >> v536;
            v315 = *(unsigned int *)(v559 + 4 * v313);
            v316 = *(unsigned int *)(v554 + ((v314 >> 6) & 0x3FFFFFFFFFFFFFCLL));
            *(_DWORD *)(v559 + 4 * v313) = v288;
            if ( (unsigned int)v315 >= (unsigned int)v18 )
            {
              v317 = v10 + v315;
              if ( *(_QWORD *)(v10 + v315) == v312 )
              {
                v318 = (char *)(v275 + 9);
                v319 = (unsigned __int16 *)(v317 + 8);
                if ( v527 <= (unsigned __int64)(v275 + 9) )
                {
                  v321 = (unsigned __int16 *)(v275 + 9);
                  goto LABEL_507;
                }
                if ( *(_QWORD *)v319 == *(_QWORD *)v318 )
                {
                  v320 = 0;
                  v319 = (unsigned __int16 *)(v510 + v315);
                  v321 = (unsigned __int16 *)(v275 + 17);
                  while ( (unsigned __int64)v321 < v527 )
                  {
                    v323 = *(_QWORD *)v319;
                    v319 += 4;
                    v322 = v323;
                    v325 = *(_QWORD *)v321;
                    v321 += 4;
                    v324 = v325;
                    v320 += 8;
                    if ( v322 != v325 )
                    {
                      v326 = v320 + (__clz(__rbit64(v324 ^ v322)) >> 3);
                      goto LABEL_527;
                    }
                  }
LABEL_507:
                  if ( (unsigned __int64)v321 < v522 && *(_DWORD *)v319 == *(_DWORD *)v321 )
                  {
                    v319 += 2;
                    v321 += 2;
                  }
                  if ( (unsigned __int64)v321 < v518 && *v319 == *v321 )
                  {
                    ++v319;
                    ++v321;
                  }
                  if ( (unsigned __int64)v321 < v11 && *(unsigned __int8 *)v319 == *(unsigned __int8 *)v321 )
                    v321 = (unsigned __int16 *)((char *)v321 + 1);
                  v326 = (char *)v321 - v318;
                }
                else
                {
                  v326 = __clz(__rbit64(*(_QWORD *)v318 ^ *(_QWORD *)v319)) >> 3;
                }
LABEL_527:
                v342 = v326 + 8;
                v343 = (unsigned int)((_DWORD)v291 - v317);
                if ( v291 <= v5 || (unsigned int)v315 <= (unsigned int)v18 )
                  goto LABEL_534;
                v363 = (unsigned __int8 *)(v514 + v315);
                while ( *v275 == *v363 )
                {
                  ++v342;
                  v344 = v275 - 1;
                  if ( v275 > v5 )
                  {
                    --v275;
                    v74 = (unsigned __int64)v363-- > v561;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_533;
                }
LABEL_566:
                v291 = v275 + 1;
                goto LABEL_534;
              }
            }
            v336 = v316 >> 8;
            if ( (unsigned __int8)v314 == (unsigned __int8)v316 && (unsigned int)v336 > (unsigned int)v539 )
            {
              v360 = (_QWORD *)(v555 + (v316 >> 8));
              if ( *v360 == v312 )
              {
                v342 = sub_1004ECFC8(v275 + 9, v360 + 1, v11, v556, v561) + 8;
                v343 = v288 - v549 - (unsigned int)v336;
                if ( v291 <= v5 )
                {
                  LODWORD(v18) = v557;
                  v285 = (_DWORD)v275 - v10;
                  goto LABEL_534;
                }
                v361 = (unsigned __int8 *)(v506 + v336);
                LODWORD(v18) = v557;
                v285 = (_DWORD)v275 - v10;
                while ( *v275 == *v361 )
                {
                  ++v342;
                  v344 = v275 - 1;
                  if ( v275 > v5 )
                  {
                    --v275;
                    v74 = (unsigned __int64)v361-- > v529;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_533;
                }
                goto LABEL_566;
              }
            }
            v338 = (char *)(v275 + 4);
            v339 = (unsigned __int16 *)(v311 + 4);
            if ( (unsigned int)v287 < (unsigned int)v18 )
            {
              v340 = v311;
              v341 = sub_1004ECFC8(v338, v339, v11, v556, v561);
              v285 = (_DWORD)v275 - v10;
              v342 = v341 + 4;
              v343 = (unsigned int)((_DWORD)v275 - v10 - v287);
              if ( v275 <= v5 || v340 <= v529 )
                goto LABEL_460;
              v344 = v275 - 1;
              v345 = (unsigned __int8 *)(v340 - 1);
              LODWORD(v18) = v557;
              while ( *v344 == *v345 )
              {
                ++v342;
                v346 = v344 - 1;
                if ( v344 > v5 )
                {
                  --v344;
                  v74 = (unsigned __int64)v345-- > v529;
                  if ( v74 )
                    continue;
                }
                goto LABEL_524;
              }
              goto LABEL_533;
            }
            if ( v527 <= (unsigned __int64)v338 )
            {
              v353 = (unsigned __int16 *)(v275 + 4);
              goto LABEL_471;
            }
            if ( *(_QWORD *)v339 == *(_QWORD *)v338 )
            {
              v352 = 0;
              v339 = (unsigned __int16 *)(v311 + 12);
              v353 = (unsigned __int16 *)(v275 + 12);
              while ( (unsigned __int64)v353 < v527 )
              {
                v355 = *(_QWORD *)v339;
                v339 += 4;
                v354 = v355;
                v357 = *(_QWORD *)v353;
                v353 += 4;
                v356 = v357;
                v352 += 8;
                if ( v354 != v357 )
                {
                  v358 = v352 + (__clz(__rbit64(v356 ^ v354)) >> 3);
                  goto LABEL_518;
                }
              }
LABEL_471:
              if ( (unsigned __int64)v353 < v522 && *(_DWORD *)v339 == *(_DWORD *)v353 )
              {
                v339 += 2;
                v353 += 2;
              }
              if ( (unsigned __int64)v353 < v518 && *v339 == *v353 )
              {
                ++v339;
                ++v353;
              }
              if ( (unsigned __int64)v353 < v11 && *(unsigned __int8 *)v339 == *(unsigned __int8 *)v353 )
                v353 = (unsigned __int16 *)((char *)v353 + 1);
              v358 = (char *)v353 - v338;
            }
            else
            {
              v358 = __clz(__rbit64(*(_QWORD *)v338 ^ *(_QWORD *)v339)) >> 3;
            }
LABEL_518:
            v342 = v358 + 4;
            v343 = (unsigned int)((_DWORD)v275 - v311);
            if ( v275 > v5 && v311 > v561 )
            {
              v344 = v275 - 1;
              v362 = (unsigned __int8 *)(v311 - 1);
              while ( *v344 == *v362 )
              {
                ++v342;
                v346 = v344 - 1;
                if ( v344 > v5 )
                {
                  --v344;
                  v74 = (unsigned __int64)v362-- > v561;
                  if ( v74 )
                    continue;
                }
LABEL_524:
                v291 = v346 + 1;
                goto LABEL_534;
              }
LABEL_533:
              v291 = v344 + 1;
              goto LABEL_534;
            }
LABEL_525:
            v291 = v275;
            goto LABEL_534;
          }
        }
      }
      else
      {
        v311 = v10 + v287;
        if ( *(_DWORD *)(v10 + v287) == *(_DWORD *)v275 )
          goto LABEL_419;
      }
      _X8 = &v275[(v275 - v5) >> 8];
      v275 = _X8 + 1;
      _X8 += 257;
      __asm { PRFM            #0, [X8] }
LABEL_564:
      v22 = v554;
      v23 = v544;
      if ( (unsigned __int64)v275 >= v560 )
      {
LABEL_754:
        a3 = v524;
        goto LABEL_755;
      }
    }
    v292 = (_DWORD)v275 - v10;
    if ( (unsigned int)v289 >= (unsigned int)v18 )
      v293 = v11;
    else
      v293 = v556;
    v294 = sub_1004ECFC8(v275 + 5, v290 + 1, v11, v293, v561);
    v295 = v291 - v5;
    v296 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v291 <= v542 )
    {
      *v296 = *(_OWORD *)v5;
      v331 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v295 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v331 + v295;
        v297 = *(_QWORD *)(a2 + 8);
        LODWORD(v18) = v557;
        v285 = v292;
        goto LABEL_458;
      }
      *(_OWORD *)(v331 + 16) = *((_OWORD *)v5 + 1);
      LODWORD(v18) = v557;
      v285 = v292;
      if ( v295 >= 33 )
      {
        v332 = v331 + v295;
        v333 = (_OWORD *)(v331 + 32);
        v334 = (__int128 *)(v5 + 48);
        do
        {
          *v333 = *(v334 - 1);
          v335 = *v334;
          v334 += 2;
          v333[1] = v335;
          v333 += 2;
        }
        while ( (unsigned __int64)v333 < v332 );
      }
    }
    else
    {
      sub_1004DD840(v296, v5, v291);
      LODWORD(v18) = v557;
      v285 = v292;
    }
    *(_QWORD *)(a2 + 24) += v295;
    v297 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v295 >= 0x10000 )
    {
      v298 = (unsigned __int64)(v297 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v298;
    }
LABEL_458:
    v342 = v294 + 4;
    *(_WORD *)(v297 + 4) = v295;
    *(_DWORD *)v297 = 1;
    v350 = v294 + 1;
    v343 = v20;
    if ( !((unsigned __int64)(v294 + 1) >> 16) )
      goto LABEL_546;
    goto LABEL_459;
  }
  if ( v7 == 6 )
  {
    if ( v29 )
    {
      if ( v26 <= 0x3D )
      {
        v151 = 0;
        do
        {
          _X16 = v22 + v151;
          __asm { PRFM            #2, [X16] }
          v151 += 64LL;
        }
        while ( v151 < 4LL << v26 );
      }
      if ( v27 <= 0x3D )
      {
        v154 = 0;
        do
        {
          _X15 = v23 + v154;
          __asm { PRFM            #2, [X15] }
          v154 += 64LL;
        }
        while ( v154 < 4LL << v27 );
      }
    }
    if ( v28 )
      v157 = a4;
    else
      v157 = a4 + 1;
    if ( (unsigned __int64)v157 >= v560 )
      goto LABEL_755;
    v551 = 64 - v8;
    v546 = 64 - v9;
    v531 = 56 - v27;
    v535 = 56 - v26;
    v541 = v11 - 32;
    v524 = a3;
    v526 = v11 - 7;
    v517 = v11 - 1;
    v521 = v11 - 3;
    v509 = v10 + 16;
    v513 = v10 - 1;
    v505 = v555 - 1;
    while ( 1 )
    {
      v158 = *(_QWORD *)v157;
      v159 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)v157;
      v160 = v159 >> v551;
      v161 = 0xCF1BBCDCBF9B0000LL * *(_QWORD *)v157;
      v162 = v159 >> v535;
      v163 = v161 >> v531;
      v164 = *(unsigned int *)(v22 + ((v159 >> v535 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v165 = *(unsigned int *)(v23 + ((v161 >> v531 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v166 = v161 >> v546;
      v167 = (_DWORD)v157 - v10;
      v168 = *(unsigned int *)(v559 + 4 * (v159 >> v551));
      v169 = *(unsigned int *)(v558 + 4 * (v161 >> v546));
      v170 = (_DWORD)v157 - v10 + 1;
      v171 = (unsigned int)(v170 - v20);
      v172 = (_DWORD *)(v555 + (unsigned int)v171 - v549);
      if ( (unsigned int)v171 >= (unsigned int)v18 )
        v172 = (_DWORD *)(v10 + v171);
      *(_DWORD *)(v558 + 4 * v166) = v167;
      *(_DWORD *)(v559 + 4 * v160) = v167;
      if ( (unsigned int)(v171 - v18) <= 0xFFFFFFFC )
      {
        v173 = v157 + 1;
        if ( *v172 == *(_DWORD *)(v157 + 1) )
          break;
      }
      if ( (unsigned int)v168 >= (unsigned int)v18 )
      {
        v181 = v10 + v168;
        if ( *(_QWORD *)(v10 + v168) == v158 )
        {
          v182 = (char *)(v157 + 8);
          v183 = (unsigned __int16 *)(v181 + 8);
          if ( v526 > (unsigned __int64)(v157 + 8) )
          {
            if ( *(_QWORD *)v183 == *(_QWORD *)v182 )
            {
              v184 = 0;
              v183 = (unsigned __int16 *)(v509 + v168);
              v185 = (unsigned __int16 *)(v157 + 16);
              while ( (unsigned __int64)v185 < v526 )
              {
                v187 = *(_QWORD *)v183;
                v183 += 4;
                v186 = v187;
                v189 = *(_QWORD *)v185;
                v185 += 4;
                v188 = v189;
                v184 += 8;
                if ( v186 != v189 )
                {
                  v190 = v184 + (__clz(__rbit64(v188 ^ v186)) >> 3);
                  goto LABEL_306;
                }
              }
              v11 = v538;
LABEL_296:
              if ( (unsigned __int64)v185 < v521 && *(_DWORD *)v183 == *(_DWORD *)v185 )
              {
                v183 += 2;
                v185 += 2;
              }
              if ( (unsigned __int64)v185 < v517 && *v183 == *v185 )
              {
                ++v183;
                ++v185;
              }
              if ( (unsigned __int64)v185 < v11 && *(unsigned __int8 *)v183 == *(unsigned __int8 *)v185 )
                v185 = (unsigned __int16 *)((char *)v185 + 1);
              v190 = (char *)v185 - v182;
            }
            else
            {
              v190 = __clz(__rbit64(*(_QWORD *)v182 ^ *(_QWORD *)v183)) >> 3;
            }
LABEL_306:
            v224 = v190 + 8;
            v225 = (unsigned int)((_DWORD)v157 - v181);
            if ( v157 > v5 && (unsigned int)v168 > (unsigned int)v18 )
            {
              v226 = v157 - 1;
              v241 = (unsigned __int8 *)(v513 + v168);
              while ( *v226 == *v241 )
              {
                ++v224;
                v228 = v226 - 1;
                if ( v226 > v5 )
                {
                  --v226;
                  v74 = (unsigned __int64)v241-- > v561;
                  if ( v74 )
                    continue;
                }
                goto LABEL_338;
              }
              goto LABEL_347;
            }
            goto LABEL_339;
          }
          v185 = (unsigned __int16 *)(v157 + 8);
          goto LABEL_296;
        }
      }
      v191 = v164 >> 8;
      if ( (unsigned __int8)v162 == (unsigned __int8)v164 && (unsigned int)v191 > (unsigned int)v539 )
      {
        v229 = (_QWORD *)(v555 + (v164 >> 8));
        if ( *v229 == v158 )
        {
          v230 = sub_1004ECFC8(v157 + 8, v229 + 1, v11, v556, v561);
          v167 = (_DWORD)v157 - v10;
          v224 = v230 + 8;
          v225 = (_DWORD)v157 - (_DWORD)v10 - v549 - (unsigned int)v191;
          if ( v157 > v5 )
          {
            v226 = v157 - 1;
            v231 = (unsigned __int8 *)(v505 + v191);
            LODWORD(v18) = v557;
            while ( *v226 == *v231 )
            {
              ++v224;
              v228 = v226 - 1;
              if ( v226 > v5 )
              {
                --v226;
                v74 = (unsigned __int64)v231-- > v529;
                if ( v74 )
                  continue;
              }
              goto LABEL_338;
            }
            goto LABEL_347;
          }
LABEL_274:
          v173 = v157;
          LODWORD(v18) = v557;
LABEL_348:
          v246 = v173 - v5;
          v247 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v173 > v541 )
          {
            v248 = v167;
            v249 = v225;
            sub_1004DD840(v247, v5, v173);
            v225 = v249;
            goto LABEL_350;
          }
          *v247 = *(_OWORD *)v5;
          v250 = *(_QWORD *)(a2 + 24);
          if ( (unsigned __int64)v246 <= 0x10 )
          {
            *(_QWORD *)(a2 + 24) = v250 + v246;
            v179 = *(_QWORD *)(a2 + 8);
          }
          else
          {
            v248 = v167;
            *(_OWORD *)(v250 + 16) = *((_OWORD *)v5 + 1);
            if ( v246 >= 33 )
            {
              v251 = v250 + v246;
              v252 = (_OWORD *)(v250 + 32);
              v253 = (__int128 *)(v5 + 48);
              do
              {
                *v252 = *(v253 - 1);
                v254 = *v253;
                v253 += 2;
                v252[1] = v254;
                v252 += 2;
              }
              while ( (unsigned __int64)v252 < v251 );
            }
LABEL_350:
            *(_QWORD *)(a2 + 24) += v246;
            v179 = *(_QWORD *)(a2 + 8);
            if ( (unsigned __int64)v246 >= 0x10000 )
            {
              v268 = (unsigned __int64)(v179 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 1;
              *(_DWORD *)(a2 + 76) = v268;
            }
            LODWORD(v18) = v557;
            v167 = v248;
          }
          *(_WORD *)(v179 + 4) = v246;
          *(_DWORD *)v179 = v225 + 3;
          v232 = v224 - 3;
          v19 = v20;
          v20 = v225;
          if ( (unsigned __int64)(v224 - 3) < 0x10000 )
          {
LABEL_360:
            *(_WORD *)(v179 + 6) = v232;
            *(_QWORD *)(a2 + 8) = v179 + 8;
            v5 = &v173[v224];
            if ( (unsigned __int64)&v173[v224] <= v560 )
            {
              v255 = *(_QWORD *)(v10 + (unsigned int)(v167 + 2));
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * v255) >> v551)) = v167 + 2;
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v551)) = (_DWORD)v5 - 2 - v10;
              *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBF9B0000LL * v255) >> v546)) = v167 + 2;
              *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)(v5 - 1)) >> v546)) = (_DWORD)v5 - 1 - v10;
              v256 = v20;
              v257 = v19;
              v11 = v538;
              while ( 1 )
              {
                v20 = v257;
                v257 = v256;
                v258 = (_DWORD)v5 - v10;
                v259 = (unsigned int)((_DWORD)v5 - v10 - v20);
                v260 = v555 - v549;
                if ( (unsigned int)v259 >= (unsigned int)v18 )
                  v260 = v10;
                if ( (unsigned int)(v259 - v18) > 0xFFFFFFFC )
                  break;
                v261 = (_DWORD *)(v260 + v259);
                if ( *v261 != *(_DWORD *)v5 )
                  break;
                if ( (unsigned int)v259 >= (unsigned int)v18 )
                  v262 = v538;
                else
                  v262 = v556;
                v263 = sub_1004ECFC8(v5 + 4, v261 + 1, v538, v262, v561);
                v264 = *(_OWORD **)(a2 + 24);
                if ( (unsigned __int64)v5 <= v541 )
                  *v264 = *(_OWORD *)v5;
                else
                  sub_1004DD840(v264, v5, v5);
                v265 = *(_QWORD *)(a2 + 8);
                *(_WORD *)(v265 + 4) = 0;
                *(_DWORD *)v265 = 1;
                LODWORD(v18) = v557;
                if ( (unsigned __int64)(v263 + 1) >= 0x10000 )
                {
                  v267 = (unsigned __int64)(v265 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 2;
                  *(_DWORD *)(a2 + 76) = v267;
                }
                *(_WORD *)(v265 + 6) = v263 + 1;
                v266 = *(_QWORD *)v5;
                *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBF9B0000LL * *(_QWORD *)v5) >> v546)) = v258;
                *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * v266) >> v551)) = v258;
                v5 += v263 + 4;
                *(_QWORD *)(a2 + 8) = v265 + 8;
                v256 = v20;
                v19 = v257;
                v157 = v5;
                if ( (unsigned __int64)v5 > v560 )
                  goto LABEL_378;
              }
              v19 = v20;
              v20 = v256;
              v157 = v5;
            }
            else
            {
              v157 = &v173[v224];
              v11 = v538;
            }
            goto LABEL_378;
          }
LABEL_273:
          v233 = (unsigned __int64)(v179 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v233;
          v20 = v225;
          goto LABEL_360;
        }
      }
      if ( (unsigned int)v169 <= (unsigned int)v18 )
      {
        v209 = v165 >> 8;
        if ( (unsigned __int8)v163 == (unsigned __int8)v165 && (unsigned int)v209 > (unsigned int)v539 )
        {
          v193 = v555 + v209;
          if ( *(_DWORD *)(v555 + v209) == *(_DWORD *)v157 )
          {
            LODWORD(v169) = v209 + v549;
LABEL_233:
            v173 = v157 + 1;
            v194 = *(_QWORD *)(v157 + 1);
            v195 = (0xCF1BBCDCB7A56463LL * v194) >> v551;
            v196 = (0xCF1BBCDCB7A56463LL * v194) >> v535;
            v197 = *(unsigned int *)(v559 + 4 * v195);
            v198 = *(unsigned int *)(v554 + ((v196 >> 6) & 0x3FFFFFFFFFFFFFCLL));
            *(_DWORD *)(v559 + 4 * v195) = v170;
            if ( (unsigned int)v197 >= (unsigned int)v18 )
            {
              v199 = v10 + v197;
              if ( *(_QWORD *)(v10 + v197) == v194 )
              {
                v200 = (char *)(v157 + 9);
                v201 = (unsigned __int16 *)(v199 + 8);
                if ( v526 <= (unsigned __int64)(v157 + 9) )
                {
                  v203 = (unsigned __int16 *)(v157 + 9);
                  goto LABEL_321;
                }
                if ( *(_QWORD *)v201 == *(_QWORD *)v200 )
                {
                  v202 = 0;
                  v201 = (unsigned __int16 *)(v509 + v197);
                  v203 = (unsigned __int16 *)(v157 + 17);
                  while ( (unsigned __int64)v203 < v526 )
                  {
                    v205 = *(_QWORD *)v201;
                    v201 += 4;
                    v204 = v205;
                    v207 = *(_QWORD *)v203;
                    v203 += 4;
                    v206 = v207;
                    v202 += 8;
                    if ( v204 != v207 )
                    {
                      v208 = v202 + (__clz(__rbit64(v206 ^ v204)) >> 3);
                      goto LABEL_341;
                    }
                  }
LABEL_321:
                  if ( (unsigned __int64)v203 < v521 && *(_DWORD *)v201 == *(_DWORD *)v203 )
                  {
                    v201 += 2;
                    v203 += 2;
                  }
                  if ( (unsigned __int64)v203 < v517 && *v201 == *v203 )
                  {
                    ++v201;
                    ++v203;
                  }
                  if ( (unsigned __int64)v203 < v11 && *(unsigned __int8 *)v201 == *(unsigned __int8 *)v203 )
                    v203 = (unsigned __int16 *)((char *)v203 + 1);
                  v208 = (char *)v203 - v200;
                }
                else
                {
                  v208 = __clz(__rbit64(*(_QWORD *)v200 ^ *(_QWORD *)v201)) >> 3;
                }
LABEL_341:
                v224 = v208 + 8;
                v225 = (unsigned int)((_DWORD)v173 - v199);
                if ( v173 <= v5 || (unsigned int)v197 <= (unsigned int)v18 )
                  goto LABEL_348;
                v245 = (unsigned __int8 *)(v513 + v197);
                while ( *v157 == *v245 )
                {
                  ++v224;
                  v226 = v157 - 1;
                  if ( v157 > v5 )
                  {
                    --v157;
                    v74 = (unsigned __int64)v245-- > v561;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_347;
                }
LABEL_380:
                v173 = v157 + 1;
                goto LABEL_348;
              }
            }
            v218 = v198 >> 8;
            if ( (unsigned __int8)v196 == (unsigned __int8)v198 && (unsigned int)v218 > (unsigned int)v539 )
            {
              v242 = (_QWORD *)(v555 + (v198 >> 8));
              if ( *v242 == v194 )
              {
                v224 = sub_1004ECFC8(v157 + 9, v242 + 1, v11, v556, v561) + 8;
                v225 = v170 - v549 - (unsigned int)v218;
                if ( v173 <= v5 )
                {
                  LODWORD(v18) = v557;
                  v167 = (_DWORD)v157 - v10;
                  goto LABEL_348;
                }
                v243 = (unsigned __int8 *)(v505 + v218);
                LODWORD(v18) = v557;
                v167 = (_DWORD)v157 - v10;
                while ( *v157 == *v243 )
                {
                  ++v224;
                  v226 = v157 - 1;
                  if ( v157 > v5 )
                  {
                    --v157;
                    v74 = (unsigned __int64)v243-- > v529;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_347;
                }
                goto LABEL_380;
              }
            }
            v220 = (char *)(v157 + 4);
            v221 = (unsigned __int16 *)(v193 + 4);
            if ( (unsigned int)v169 < (unsigned int)v18 )
            {
              v222 = v193;
              v223 = sub_1004ECFC8(v220, v221, v11, v556, v561);
              v167 = (_DWORD)v157 - v10;
              v224 = v223 + 4;
              v225 = (unsigned int)((_DWORD)v157 - v10 - v169);
              if ( v157 <= v5 || v222 <= v529 )
                goto LABEL_274;
              v226 = v157 - 1;
              v227 = (unsigned __int8 *)(v222 - 1);
              LODWORD(v18) = v557;
              while ( *v226 == *v227 )
              {
                ++v224;
                v228 = v226 - 1;
                if ( v226 > v5 )
                {
                  --v226;
                  v74 = (unsigned __int64)v227-- > v529;
                  if ( v74 )
                    continue;
                }
                goto LABEL_338;
              }
              goto LABEL_347;
            }
            if ( v526 <= (unsigned __int64)v220 )
            {
              v235 = (unsigned __int16 *)(v157 + 4);
              goto LABEL_285;
            }
            if ( *(_QWORD *)v221 == *(_QWORD *)v220 )
            {
              v234 = 0;
              v221 = (unsigned __int16 *)(v193 + 12);
              v235 = (unsigned __int16 *)(v157 + 12);
              while ( (unsigned __int64)v235 < v526 )
              {
                v237 = *(_QWORD *)v221;
                v221 += 4;
                v236 = v237;
                v239 = *(_QWORD *)v235;
                v235 += 4;
                v238 = v239;
                v234 += 8;
                if ( v236 != v239 )
                {
                  v240 = v234 + (__clz(__rbit64(v238 ^ v236)) >> 3);
                  goto LABEL_332;
                }
              }
LABEL_285:
              if ( (unsigned __int64)v235 < v521 && *(_DWORD *)v221 == *(_DWORD *)v235 )
              {
                v221 += 2;
                v235 += 2;
              }
              if ( (unsigned __int64)v235 < v517 && *v221 == *v235 )
              {
                ++v221;
                ++v235;
              }
              if ( (unsigned __int64)v235 < v11 && *(unsigned __int8 *)v221 == *(unsigned __int8 *)v235 )
                v235 = (unsigned __int16 *)((char *)v235 + 1);
              v240 = (char *)v235 - v220;
            }
            else
            {
              v240 = __clz(__rbit64(*(_QWORD *)v220 ^ *(_QWORD *)v221)) >> 3;
            }
LABEL_332:
            v224 = v240 + 4;
            v225 = (unsigned int)((_DWORD)v157 - v193);
            if ( v157 > v5 && v193 > v561 )
            {
              v226 = v157 - 1;
              v244 = (unsigned __int8 *)(v193 - 1);
              while ( *v226 == *v244 )
              {
                ++v224;
                v228 = v226 - 1;
                if ( v226 > v5 )
                {
                  --v226;
                  v74 = (unsigned __int64)v244-- > v561;
                  if ( v74 )
                    continue;
                }
LABEL_338:
                v173 = v228 + 1;
                goto LABEL_348;
              }
LABEL_347:
              v173 = v226 + 1;
              goto LABEL_348;
            }
LABEL_339:
            v173 = v157;
            goto LABEL_348;
          }
        }
      }
      else
      {
        v193 = v10 + v169;
        if ( *(_DWORD *)(v10 + v169) == *(_DWORD *)v157 )
          goto LABEL_233;
      }
      _X8 = &v157[(v157 - v5) >> 8];
      v157 = _X8 + 1;
      _X8 += 257;
      __asm { PRFM            #0, [X8] }
LABEL_378:
      v22 = v554;
      v23 = v544;
      if ( (unsigned __int64)v157 >= v560 )
        goto LABEL_754;
    }
    v174 = (_DWORD)v157 - v10;
    if ( (unsigned int)v171 >= (unsigned int)v18 )
      v175 = v11;
    else
      v175 = v556;
    v176 = sub_1004ECFC8(v157 + 5, v172 + 1, v11, v175, v561);
    v177 = v173 - v5;
    v178 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v173 <= v541 )
    {
      *v178 = *(_OWORD *)v5;
      v213 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v177 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v213 + v177;
        v179 = *(_QWORD *)(a2 + 8);
        LODWORD(v18) = v557;
        v167 = v174;
        goto LABEL_272;
      }
      *(_OWORD *)(v213 + 16) = *((_OWORD *)v5 + 1);
      LODWORD(v18) = v557;
      v167 = v174;
      if ( v177 >= 33 )
      {
        v214 = v213 + v177;
        v215 = (_OWORD *)(v213 + 32);
        v216 = (__int128 *)(v5 + 48);
        do
        {
          *v215 = *(v216 - 1);
          v217 = *v216;
          v216 += 2;
          v215[1] = v217;
          v215 += 2;
        }
        while ( (unsigned __int64)v215 < v214 );
      }
    }
    else
    {
      sub_1004DD840(v178, v5, v173);
      LODWORD(v18) = v557;
      v167 = v174;
    }
    *(_QWORD *)(a2 + 24) += v177;
    v179 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v177 >= 0x10000 )
    {
      v180 = (unsigned __int64)(v179 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v180;
    }
LABEL_272:
    v224 = v176 + 4;
    *(_WORD *)(v179 + 4) = v177;
    *(_DWORD *)v179 = 1;
    v232 = v176 + 1;
    v225 = v20;
    if ( !((unsigned __int64)(v176 + 1) >> 16) )
      goto LABEL_360;
    goto LABEL_273;
  }
  if ( v7 != 7 )
  {
    if ( v29 )
    {
      if ( v26 <= 0x3D )
      {
        v387 = 0;
        do
        {
          _X16 = v22 + v387;
          __asm { PRFM            #2, [X16] }
          v387 += 64LL;
        }
        while ( v387 < 4LL << v26 );
      }
      if ( v27 <= 0x3D )
      {
        v390 = 0;
        do
        {
          _X15 = v23 + v390;
          __asm { PRFM            #2, [X15] }
          v390 += 64LL;
        }
        while ( v390 < 4LL << v27 );
      }
    }
    if ( v28 )
      v393 = a4;
    else
      v393 = a4 + 1;
    if ( (unsigned __int64)v393 >= v560 )
      goto LABEL_755;
    v553 = 64 - v8;
    v548 = 32 - v9;
    v537 = 56 - v26;
    v533 = 24 - v27;
    v543 = v11 - 32;
    v524 = a3;
    v528 = v11 - 7;
    v519 = v11 - 1;
    v523 = v11 - 3;
    v511 = v10 + 16;
    v515 = v10 - 1;
    v507 = v555 - 1;
    while ( 1 )
    {
      v394 = *(_QWORD *)v393;
      v395 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)v393;
      v396 = v395 >> v553;
      v397 = -1640531535 * *(_QWORD *)v393;
      v398 = v395 >> v537;
      v399 = v397 >> v533;
      v400 = *(unsigned int *)(v22 + ((v395 >> v537 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v401 = *(unsigned int *)(v23 + 4LL * (v397 >> v533 >> 8));
      v402 = v397 >> v548;
      v403 = (_DWORD)v393 - v10;
      v404 = *(unsigned int *)(v559 + 4 * (v395 >> v553));
      v405 = *(unsigned int *)(v558 + 4LL * (v397 >> v548));
      v406 = (_DWORD)v393 - v10 + 1;
      v407 = (unsigned int)(v406 - v20);
      v408 = (_DWORD *)(v555 + (unsigned int)v407 - v549);
      if ( (unsigned int)v407 >= (unsigned int)v18 )
        v408 = (_DWORD *)(v10 + v407);
      *(_DWORD *)(v558 + 4LL * v402) = v403;
      *(_DWORD *)(v559 + 4 * v396) = v403;
      if ( (unsigned int)(v407 - v18) <= 0xFFFFFFFC )
      {
        v409 = v393 + 1;
        if ( *v408 == *(_DWORD *)(v393 + 1) )
          break;
      }
      if ( (unsigned int)v404 >= (unsigned int)v18 )
      {
        v417 = v10 + v404;
        if ( *(_QWORD *)(v10 + v404) == v394 )
        {
          v418 = (char *)(v393 + 8);
          v419 = (unsigned __int16 *)(v417 + 8);
          if ( v528 > (unsigned __int64)(v393 + 8) )
          {
            if ( *(_QWORD *)v419 == *(_QWORD *)v418 )
            {
              v420 = 0;
              v419 = (unsigned __int16 *)(v511 + v404);
              v421 = (unsigned __int16 *)(v393 + 16);
              while ( (unsigned __int64)v421 < v528 )
              {
                v423 = *(_QWORD *)v419;
                v419 += 4;
                v422 = v423;
                v425 = *(_QWORD *)v421;
                v421 += 4;
                v424 = v425;
                v420 += 8;
                if ( v422 != v425 )
                {
                  v426 = v420 + (__clz(__rbit64(v424 ^ v422)) >> 3);
                  goto LABEL_678;
                }
              }
              v11 = v538;
LABEL_668:
              if ( (unsigned __int64)v421 < v523 && *(_DWORD *)v419 == *(_DWORD *)v421 )
              {
                v419 += 2;
                v421 += 2;
              }
              if ( (unsigned __int64)v421 < v519 && *v419 == *v421 )
              {
                ++v419;
                ++v421;
              }
              if ( (unsigned __int64)v421 < v11 && *(unsigned __int8 *)v419 == *(unsigned __int8 *)v421 )
                v421 = (unsigned __int16 *)((char *)v421 + 1);
              v426 = (char *)v421 - v418;
            }
            else
            {
              v426 = __clz(__rbit64(*(_QWORD *)v418 ^ *(_QWORD *)v419)) >> 3;
            }
LABEL_678:
            v460 = v426 + 8;
            v461 = (unsigned int)((_DWORD)v393 - v417);
            if ( v393 > v5 && (unsigned int)v404 > (unsigned int)v18 )
            {
              v462 = v393 - 1;
              v477 = (unsigned __int8 *)(v515 + v404);
              while ( *v462 == *v477 )
              {
                ++v460;
                v464 = v462 - 1;
                if ( v462 > v5 )
                {
                  --v462;
                  v74 = (unsigned __int64)v477-- > v561;
                  if ( v74 )
                    continue;
                }
                goto LABEL_710;
              }
              goto LABEL_719;
            }
            goto LABEL_711;
          }
          v421 = (unsigned __int16 *)(v393 + 8);
          goto LABEL_668;
        }
      }
      v427 = v400 >> 8;
      if ( (unsigned __int8)v398 == (unsigned __int8)v400 && (unsigned int)v427 > (unsigned int)v539 )
      {
        v465 = (_QWORD *)(v555 + (v400 >> 8));
        if ( *v465 == v394 )
        {
          v466 = sub_1004ECFC8(v393 + 8, v465 + 1, v11, v556, v561);
          v403 = (_DWORD)v393 - v10;
          v460 = v466 + 8;
          v461 = (_DWORD)v393 - (_DWORD)v10 - v549 - (unsigned int)v427;
          if ( v393 > v5 )
          {
            v462 = v393 - 1;
            v467 = (unsigned __int8 *)(v507 + v427);
            LODWORD(v18) = v557;
            while ( *v462 == *v467 )
            {
              ++v460;
              v464 = v462 - 1;
              if ( v462 > v5 )
              {
                --v462;
                v74 = (unsigned __int64)v467-- > v529;
                if ( v74 )
                  continue;
              }
              goto LABEL_710;
            }
            goto LABEL_719;
          }
LABEL_646:
          v409 = v393;
          LODWORD(v18) = v557;
LABEL_720:
          v482 = v409 - v5;
          v483 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v409 > v543 )
          {
            v484 = v403;
            v485 = v461;
            sub_1004DD840(v483, v5, v409);
            v461 = v485;
            goto LABEL_722;
          }
          *v483 = *(_OWORD *)v5;
          v486 = *(_QWORD *)(a2 + 24);
          if ( (unsigned __int64)v482 <= 0x10 )
          {
            *(_QWORD *)(a2 + 24) = v486 + v482;
            v415 = *(_QWORD *)(a2 + 8);
          }
          else
          {
            v484 = v403;
            *(_OWORD *)(v486 + 16) = *((_OWORD *)v5 + 1);
            if ( v482 >= 33 )
            {
              v487 = v486 + v482;
              v488 = (_OWORD *)(v486 + 32);
              v489 = (__int128 *)(v5 + 48);
              do
              {
                *v488 = *(v489 - 1);
                v490 = *v489;
                v489 += 2;
                v488[1] = v490;
                v488 += 2;
              }
              while ( (unsigned __int64)v488 < v487 );
            }
LABEL_722:
            *(_QWORD *)(a2 + 24) += v482;
            v415 = *(_QWORD *)(a2 + 8);
            if ( (unsigned __int64)v482 >= 0x10000 )
            {
              v502 = (unsigned __int64)(v415 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 1;
              *(_DWORD *)(a2 + 76) = v502;
            }
            LODWORD(v18) = v557;
            v403 = v484;
          }
          *(_WORD *)(v415 + 4) = v482;
          *(_DWORD *)v415 = v461 + 3;
          v468 = v460 - 3;
          v19 = v20;
          v20 = v461;
          if ( (unsigned __int64)(v460 - 3) < 0x10000 )
          {
LABEL_732:
            *(_WORD *)(v415 + 6) = v468;
            *(_QWORD *)(a2 + 8) = v415 + 8;
            v5 = &v409[v460];
            if ( (unsigned __int64)&v409[v460] <= v560 )
            {
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v10 + (unsigned int)(v403 + 2))) >> v553)) = v403 + 2;
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v553)) = (_DWORD)v5 - 2 - v10;
              *(_DWORD *)(v558
                        + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v10 + (unsigned int)(v403 + 2))) >> v548)) = v403 + 2;
              *(_DWORD *)(v558 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v5 - 1)) >> v548)) = (_DWORD)v5 - 1 - v10;
              v491 = v20;
              v492 = v19;
              v11 = v538;
              while ( 1 )
              {
                v20 = v492;
                v492 = v491;
                v493 = (_DWORD)v5 - v10;
                v494 = (unsigned int)((_DWORD)v5 - v10 - v20);
                v495 = v555 - v549;
                if ( (unsigned int)v494 >= (unsigned int)v18 )
                  v495 = v10;
                if ( (unsigned int)(v494 - v18) > 0xFFFFFFFC )
                  break;
                v496 = (_DWORD *)(v495 + v494);
                if ( *v496 != *(_DWORD *)v5 )
                  break;
                if ( (unsigned int)v494 >= (unsigned int)v18 )
                  v497 = v538;
                else
                  v497 = v556;
                v498 = sub_1004ECFC8(v5 + 4, v496 + 1, v538, v497, v561);
                v499 = *(_OWORD **)(a2 + 24);
                if ( (unsigned __int64)v5 <= v543 )
                  *v499 = *(_OWORD *)v5;
                else
                  sub_1004DD840(v499, v5, v5);
                v500 = *(_QWORD *)(a2 + 8);
                *(_WORD *)(v500 + 4) = 0;
                *(_DWORD *)v500 = 1;
                LODWORD(v18) = v557;
                if ( (unsigned __int64)(v498 + 1) >= 0x10000 )
                {
                  v501 = (unsigned __int64)(v500 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 2;
                  *(_DWORD *)(a2 + 76) = v501;
                }
                *(_DWORD *)(v558 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)v5) >> v548)) = v493;
                *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)v5) >> v553)) = v493;
                v5 += v498 + 4;
                *(_WORD *)(v500 + 6) = v498 + 1;
                *(_QWORD *)(a2 + 8) = v500 + 8;
                v491 = v20;
                v19 = v492;
                v393 = v5;
                if ( (unsigned __int64)v5 > v560 )
                  goto LABEL_750;
              }
              v19 = v20;
              v20 = v491;
              v393 = v5;
            }
            else
            {
              v393 = &v409[v460];
              v11 = v538;
            }
            goto LABEL_750;
          }
LABEL_645:
          v469 = (unsigned __int64)(v415 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v469;
          v20 = v461;
          goto LABEL_732;
        }
      }
      if ( (unsigned int)v405 <= (unsigned int)v18 )
      {
        v445 = v401 >> 8;
        if ( (unsigned __int8)v399 == (unsigned __int8)v401 && (unsigned int)v445 > (unsigned int)v539 )
        {
          v429 = v555 + v445;
          if ( *(_DWORD *)(v555 + v445) == *(_DWORD *)v393 )
          {
            LODWORD(v405) = v445 + v549;
LABEL_605:
            v409 = v393 + 1;
            v430 = *(_QWORD *)(v393 + 1);
            v431 = (0xCF1BBCDCB7A56463LL * v430) >> v553;
            v432 = (0xCF1BBCDCB7A56463LL * v430) >> v537;
            v433 = *(unsigned int *)(v559 + 4 * v431);
            v434 = *(unsigned int *)(v554 + ((v432 >> 6) & 0x3FFFFFFFFFFFFFCLL));
            *(_DWORD *)(v559 + 4 * v431) = v406;
            if ( (unsigned int)v433 >= (unsigned int)v18 )
            {
              v435 = v10 + v433;
              if ( *(_QWORD *)(v10 + v433) == v430 )
              {
                v436 = (char *)(v393 + 9);
                v437 = (unsigned __int16 *)(v435 + 8);
                if ( v528 <= (unsigned __int64)(v393 + 9) )
                {
                  v439 = (unsigned __int16 *)(v393 + 9);
                  goto LABEL_693;
                }
                if ( *(_QWORD *)v437 == *(_QWORD *)v436 )
                {
                  v438 = 0;
                  v437 = (unsigned __int16 *)(v511 + v433);
                  v439 = (unsigned __int16 *)(v393 + 17);
                  while ( (unsigned __int64)v439 < v528 )
                  {
                    v441 = *(_QWORD *)v437;
                    v437 += 4;
                    v440 = v441;
                    v443 = *(_QWORD *)v439;
                    v439 += 4;
                    v442 = v443;
                    v438 += 8;
                    if ( v440 != v443 )
                    {
                      v444 = v438 + (__clz(__rbit64(v442 ^ v440)) >> 3);
                      goto LABEL_713;
                    }
                  }
LABEL_693:
                  if ( (unsigned __int64)v439 < v523 && *(_DWORD *)v437 == *(_DWORD *)v439 )
                  {
                    v437 += 2;
                    v439 += 2;
                  }
                  if ( (unsigned __int64)v439 < v519 && *v437 == *v439 )
                  {
                    ++v437;
                    ++v439;
                  }
                  if ( (unsigned __int64)v439 < v11 && *(unsigned __int8 *)v437 == *(unsigned __int8 *)v439 )
                    v439 = (unsigned __int16 *)((char *)v439 + 1);
                  v444 = (char *)v439 - v436;
                }
                else
                {
                  v444 = __clz(__rbit64(*(_QWORD *)v436 ^ *(_QWORD *)v437)) >> 3;
                }
LABEL_713:
                v460 = v444 + 8;
                v461 = (unsigned int)((_DWORD)v409 - v435);
                if ( v409 <= v5 || (unsigned int)v433 <= (unsigned int)v18 )
                  goto LABEL_720;
                v481 = (unsigned __int8 *)(v515 + v433);
                while ( *v393 == *v481 )
                {
                  ++v460;
                  v462 = v393 - 1;
                  if ( v393 > v5 )
                  {
                    --v393;
                    v74 = (unsigned __int64)v481-- > v561;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_719;
                }
LABEL_752:
                v409 = v393 + 1;
                goto LABEL_720;
              }
            }
            v454 = v434 >> 8;
            if ( (unsigned __int8)v432 == (unsigned __int8)v434 && (unsigned int)v454 > (unsigned int)v539 )
            {
              v478 = (_QWORD *)(v555 + (v434 >> 8));
              if ( *v478 == v430 )
              {
                v460 = sub_1004ECFC8(v393 + 9, v478 + 1, v11, v556, v561) + 8;
                v461 = v406 - v549 - (unsigned int)v454;
                if ( v409 <= v5 )
                {
                  LODWORD(v18) = v557;
                  v403 = (_DWORD)v393 - v10;
                  goto LABEL_720;
                }
                v479 = (unsigned __int8 *)(v507 + v454);
                LODWORD(v18) = v557;
                v403 = (_DWORD)v393 - v10;
                while ( *v393 == *v479 )
                {
                  ++v460;
                  v462 = v393 - 1;
                  if ( v393 > v5 )
                  {
                    --v393;
                    v74 = (unsigned __int64)v479-- > v529;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_719;
                }
                goto LABEL_752;
              }
            }
            v456 = (char *)(v393 + 4);
            v457 = (unsigned __int16 *)(v429 + 4);
            if ( (unsigned int)v405 < (unsigned int)v18 )
            {
              v458 = v429;
              v459 = sub_1004ECFC8(v456, v457, v11, v556, v561);
              v403 = (_DWORD)v393 - v10;
              v460 = v459 + 4;
              v461 = (unsigned int)((_DWORD)v393 - v10 - v405);
              if ( v393 <= v5 || v458 <= v529 )
                goto LABEL_646;
              v462 = v393 - 1;
              v463 = (unsigned __int8 *)(v458 - 1);
              LODWORD(v18) = v557;
              while ( *v462 == *v463 )
              {
                ++v460;
                v464 = v462 - 1;
                if ( v462 > v5 )
                {
                  --v462;
                  v74 = (unsigned __int64)v463-- > v529;
                  if ( v74 )
                    continue;
                }
                goto LABEL_710;
              }
              goto LABEL_719;
            }
            if ( v528 <= (unsigned __int64)v456 )
            {
              v471 = (unsigned __int16 *)(v393 + 4);
              goto LABEL_657;
            }
            if ( *(_QWORD *)v457 == *(_QWORD *)v456 )
            {
              v470 = 0;
              v457 = (unsigned __int16 *)(v429 + 12);
              v471 = (unsigned __int16 *)(v393 + 12);
              while ( (unsigned __int64)v471 < v528 )
              {
                v473 = *(_QWORD *)v457;
                v457 += 4;
                v472 = v473;
                v475 = *(_QWORD *)v471;
                v471 += 4;
                v474 = v475;
                v470 += 8;
                if ( v472 != v475 )
                {
                  v476 = v470 + (__clz(__rbit64(v474 ^ v472)) >> 3);
                  goto LABEL_704;
                }
              }
LABEL_657:
              if ( (unsigned __int64)v471 < v523 && *(_DWORD *)v457 == *(_DWORD *)v471 )
              {
                v457 += 2;
                v471 += 2;
              }
              if ( (unsigned __int64)v471 < v519 && *v457 == *v471 )
              {
                ++v457;
                ++v471;
              }
              if ( (unsigned __int64)v471 < v11 && *(unsigned __int8 *)v457 == *(unsigned __int8 *)v471 )
                v471 = (unsigned __int16 *)((char *)v471 + 1);
              v476 = (char *)v471 - v456;
            }
            else
            {
              v476 = __clz(__rbit64(*(_QWORD *)v456 ^ *(_QWORD *)v457)) >> 3;
            }
LABEL_704:
            v460 = v476 + 4;
            v461 = (unsigned int)((_DWORD)v393 - v429);
            if ( v393 > v5 && v429 > v561 )
            {
              v462 = v393 - 1;
              v480 = (unsigned __int8 *)(v429 - 1);
              while ( *v462 == *v480 )
              {
                ++v460;
                v464 = v462 - 1;
                if ( v462 > v5 )
                {
                  --v462;
                  v74 = (unsigned __int64)v480-- > v561;
                  if ( v74 )
                    continue;
                }
LABEL_710:
                v409 = v464 + 1;
                goto LABEL_720;
              }
LABEL_719:
              v409 = v462 + 1;
              goto LABEL_720;
            }
LABEL_711:
            v409 = v393;
            goto LABEL_720;
          }
        }
      }
      else
      {
        v429 = v10 + v405;
        if ( *(_DWORD *)(v10 + v405) == *(_DWORD *)v393 )
          goto LABEL_605;
      }
      _X8 = &v393[(v393 - v5) >> 8];
      v393 = _X8 + 1;
      _X8 += 257;
      __asm { PRFM            #0, [X8] }
LABEL_750:
      v22 = v554;
      v23 = v544;
      if ( (unsigned __int64)v393 >= v560 )
        goto LABEL_754;
    }
    v410 = (_DWORD)v393 - v10;
    if ( (unsigned int)v407 >= (unsigned int)v18 )
      v411 = v11;
    else
      v411 = v556;
    v412 = sub_1004ECFC8(v393 + 5, v408 + 1, v11, v411, v561);
    v413 = v409 - v5;
    v414 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v409 <= v543 )
    {
      *v414 = *(_OWORD *)v5;
      v449 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v413 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v449 + v413;
        v415 = *(_QWORD *)(a2 + 8);
        LODWORD(v18) = v557;
        v403 = v410;
        goto LABEL_644;
      }
      *(_OWORD *)(v449 + 16) = *((_OWORD *)v5 + 1);
      LODWORD(v18) = v557;
      v403 = v410;
      if ( v413 >= 33 )
      {
        v450 = v449 + v413;
        v451 = (_OWORD *)(v449 + 32);
        v452 = (__int128 *)(v5 + 48);
        do
        {
          *v451 = *(v452 - 1);
          v453 = *v452;
          v452 += 2;
          v451[1] = v453;
          v451 += 2;
        }
        while ( (unsigned __int64)v451 < v450 );
      }
    }
    else
    {
      sub_1004DD840(v414, v5, v409);
      LODWORD(v18) = v557;
      v403 = v410;
    }
    *(_QWORD *)(a2 + 24) += v413;
    v415 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v413 >= 0x10000 )
    {
      v416 = (unsigned __int64)(v415 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v416;
    }
LABEL_644:
    v460 = v412 + 4;
    *(_WORD *)(v415 + 4) = v413;
    *(_DWORD *)v415 = 1;
    v468 = v412 + 1;
    v461 = v20;
    if ( !((unsigned __int64)(v412 + 1) >> 16) )
      goto LABEL_732;
    goto LABEL_645;
  }
  if ( v29 )
  {
    if ( v26 <= 0x3D )
    {
      v30 = 0;
      do
      {
        _X16 = v22 + v30;
        __asm { PRFM            #2, [X16] }
        v30 += 64LL;
      }
      while ( v30 < 4LL << v26 );
    }
    if ( v27 <= 0x3D )
    {
      v36 = 0;
      do
      {
        _X15 = v23 + v36;
        __asm { PRFM            #2, [X15] }
        v36 += 64LL;
      }
      while ( v36 < 4LL << v27 );
    }
  }
  if ( v28 )
    v39 = a4;
  else
    v39 = a4 + 1;
  if ( (unsigned __int64)v39 < v560 )
  {
    v550 = 64 - v8;
    v545 = 64 - v9;
    v530 = 56 - v27;
    v534 = 56 - v26;
    v540 = v11 - 32;
    v524 = a3;
    v525 = v11 - 7;
    v516 = v11 - 1;
    v520 = v11 - 3;
    v508 = v10 + 16;
    v512 = v10 - 1;
    v504 = v555 - 1;
    while ( 1 )
    {
      v40 = *(_QWORD *)v39;
      v41 = 0xCF1BBCDCB7A56463LL * *(_QWORD *)v39;
      v42 = v41 >> v550;
      v43 = 0xCF1BBCDCBFA56300LL * *(_QWORD *)v39;
      v44 = v41 >> v534;
      v45 = v43 >> v530;
      v46 = *(unsigned int *)(v22 + ((v41 >> v534 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v47 = *(unsigned int *)(v23 + ((v43 >> v530 >> 6) & 0x3FFFFFFFFFFFFFCLL));
      v48 = v43 >> v545;
      v49 = (_DWORD)v39 - v10;
      v50 = *(unsigned int *)(v559 + 4 * (v41 >> v550));
      v51 = *(unsigned int *)(v558 + 4 * (v43 >> v545));
      v52 = (_DWORD)v39 - v10 + 1;
      v53 = (unsigned int)(v52 - v20);
      v54 = (_DWORD *)(v555 + (unsigned int)v53 - v549);
      if ( (unsigned int)v53 >= (unsigned int)v18 )
        v54 = (_DWORD *)(v10 + v53);
      *(_DWORD *)(v558 + 4 * v48) = v49;
      *(_DWORD *)(v559 + 4 * v42) = v49;
      if ( (unsigned int)(v53 - v18) <= 0xFFFFFFFC )
      {
        v55 = v39 + 1;
        if ( *v54 == *(_DWORD *)(v39 + 1) )
          break;
      }
      if ( (unsigned int)v50 >= (unsigned int)v18 )
      {
        v63 = v10 + v50;
        if ( *(_QWORD *)(v10 + v50) == v40 )
        {
          v64 = (char *)(v39 + 8);
          v65 = (unsigned __int16 *)(v63 + 8);
          if ( v525 > (unsigned __int64)(v39 + 8) )
          {
            if ( *(_QWORD *)v65 == *(_QWORD *)v64 )
            {
              v66 = 0;
              v65 = (unsigned __int16 *)(v508 + v50);
              v67 = (unsigned __int16 *)(v39 + 16);
              while ( (unsigned __int64)v67 < v525 )
              {
                v69 = *(_QWORD *)v65;
                v65 += 4;
                v68 = v69;
                v71 = *(_QWORD *)v67;
                v67 += 4;
                v70 = v71;
                v66 += 8;
                if ( v68 != v71 )
                {
                  v72 = v66 + (__clz(__rbit64(v70 ^ v68)) >> 3);
                  goto LABEL_120;
                }
              }
              v11 = v538;
LABEL_110:
              if ( (unsigned __int64)v67 < v520 && *(_DWORD *)v65 == *(_DWORD *)v67 )
              {
                v65 += 2;
                v67 += 2;
              }
              if ( (unsigned __int64)v67 < v516 && *v65 == *v67 )
              {
                ++v65;
                ++v67;
              }
              if ( (unsigned __int64)v67 < v11 && *(unsigned __int8 *)v65 == *(unsigned __int8 *)v67 )
                v67 = (unsigned __int16 *)((char *)v67 + 1);
              v72 = (char *)v67 - v64;
            }
            else
            {
              v72 = __clz(__rbit64(*(_QWORD *)v64 ^ *(_QWORD *)v65)) >> 3;
            }
LABEL_120:
            v106 = v72 + 8;
            v107 = (unsigned int)((_DWORD)v39 - v63);
            if ( v39 > v5 && (unsigned int)v50 > (unsigned int)v18 )
            {
              v108 = v39 - 1;
              v123 = (unsigned __int8 *)(v512 + v50);
              while ( *v108 == *v123 )
              {
                ++v106;
                v110 = v108 - 1;
                if ( v108 > v5 )
                {
                  --v108;
                  v74 = (unsigned __int64)v123-- > v561;
                  if ( v74 )
                    continue;
                }
                goto LABEL_152;
              }
              goto LABEL_161;
            }
            goto LABEL_153;
          }
          v67 = (unsigned __int16 *)(v39 + 8);
          goto LABEL_110;
        }
      }
      v73 = v46 >> 8;
      v74 = (unsigned __int8)v44 == (unsigned __int8)v46 && (unsigned int)v73 > (unsigned int)v539;
      if ( v74 )
      {
        v111 = (_QWORD *)(v555 + (v46 >> 8));
        if ( *v111 == v40 )
        {
          v112 = sub_1004ECFC8(v39 + 8, v111 + 1, v11, v556, v561);
          v49 = (_DWORD)v39 - v10;
          v106 = v112 + 8;
          v107 = (_DWORD)v39 - (_DWORD)v10 - v549 - (unsigned int)v73;
          if ( v39 > v5 )
          {
            v108 = v39 - 1;
            v113 = (unsigned __int8 *)(v504 + v73);
            LODWORD(v18) = v557;
            while ( *v108 == *v113 )
            {
              ++v106;
              v110 = v108 - 1;
              if ( v108 > v5 )
              {
                --v108;
                v74 = (unsigned __int64)v113-- > v529;
                if ( v74 )
                  continue;
              }
              goto LABEL_152;
            }
            goto LABEL_161;
          }
LABEL_88:
          v55 = v39;
          LODWORD(v18) = v557;
LABEL_162:
          v128 = v55 - v5;
          v129 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v55 > v540 )
          {
            v130 = v49;
            v131 = v107;
            sub_1004DD840(v129, v5, v55);
            v107 = v131;
            goto LABEL_164;
          }
          *v129 = *(_OWORD *)v5;
          v132 = *(_QWORD *)(a2 + 24);
          if ( (unsigned __int64)v128 <= 0x10 )
          {
            *(_QWORD *)(a2 + 24) = v132 + v128;
            v61 = *(_QWORD *)(a2 + 8);
          }
          else
          {
            v130 = v49;
            *(_OWORD *)(v132 + 16) = *((_OWORD *)v5 + 1);
            if ( v128 >= 33 )
            {
              v133 = v132 + v128;
              v134 = (_OWORD *)(v132 + 32);
              v135 = (__int128 *)(v5 + 48);
              do
              {
                *v134 = *(v135 - 1);
                v136 = *v135;
                v135 += 2;
                v134[1] = v136;
                v134 += 2;
              }
              while ( (unsigned __int64)v134 < v133 );
            }
LABEL_164:
            *(_QWORD *)(a2 + 24) += v128;
            v61 = *(_QWORD *)(a2 + 8);
            if ( (unsigned __int64)v128 >= 0x10000 )
            {
              v150 = (unsigned __int64)(v61 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 1;
              *(_DWORD *)(a2 + 76) = v150;
            }
            LODWORD(v18) = v557;
            v49 = v130;
          }
          *(_WORD *)(v61 + 4) = v128;
          *(_DWORD *)v61 = v107 + 3;
          v114 = v106 - 3;
          v19 = v20;
          v20 = v107;
          if ( (unsigned __int64)(v106 - 3) < 0x10000 )
          {
LABEL_174:
            *(_WORD *)(v61 + 6) = v114;
            *(_QWORD *)(a2 + 8) = v61 + 8;
            v5 = &v55[v106];
            if ( (unsigned __int64)&v55[v106] <= v560 )
            {
              v137 = *(_QWORD *)(v10 + (unsigned int)(v49 + 2));
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * v137) >> v550)) = v49 + 2;
              *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * *(_QWORD *)(v5 - 2)) >> v550)) = (_DWORD)v5 - 2 - v10;
              *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBFA56300LL * v137) >> v545)) = v49 + 2;
              *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)(v5 - 1)) >> v545)) = (_DWORD)v5 - 1 - v10;
              v138 = v20;
              v139 = v19;
              v11 = v538;
              while ( 1 )
              {
                v20 = v139;
                v139 = v138;
                v140 = (_DWORD)v5 - v10;
                v141 = (unsigned int)((_DWORD)v5 - v10 - v20);
                v142 = v555 - v549;
                if ( (unsigned int)v141 >= (unsigned int)v18 )
                  v142 = v10;
                if ( (unsigned int)(v141 - v18) > 0xFFFFFFFC )
                  break;
                v143 = (_DWORD *)(v142 + v141);
                if ( *v143 != *(_DWORD *)v5 )
                  break;
                if ( (unsigned int)v141 >= (unsigned int)v18 )
                  v144 = v538;
                else
                  v144 = v556;
                v145 = sub_1004ECFC8(v5 + 4, v143 + 1, v538, v144, v561);
                v146 = *(_OWORD **)(a2 + 24);
                if ( (unsigned __int64)v5 <= v540 )
                  *v146 = *(_OWORD *)v5;
                else
                  sub_1004DD840(v146, v5, v5);
                v147 = *(_QWORD *)(a2 + 8);
                *(_WORD *)(v147 + 4) = 0;
                *(_DWORD *)v147 = 1;
                LODWORD(v18) = v557;
                if ( (unsigned __int64)(v145 + 1) >= 0x10000 )
                {
                  v149 = (unsigned __int64)(v147 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 2;
                  *(_DWORD *)(a2 + 76) = v149;
                }
                *(_WORD *)(v147 + 6) = v145 + 1;
                v148 = *(_QWORD *)v5;
                *(_DWORD *)(v558 + 4 * ((0xCF1BBCDCBFA56300LL * *(_QWORD *)v5) >> v545)) = v140;
                *(_DWORD *)(v559 + 4 * ((0xCF1BBCDCB7A56463LL * v148) >> v550)) = v140;
                v5 += v145 + 4;
                *(_QWORD *)(a2 + 8) = v147 + 8;
                v138 = v20;
                v19 = v139;
                v39 = v5;
                if ( (unsigned __int64)v5 > v560 )
                  goto LABEL_192;
              }
              v19 = v20;
              v20 = v138;
              v39 = v5;
            }
            else
            {
              v39 = &v55[v106];
              v11 = v538;
            }
            goto LABEL_192;
          }
LABEL_87:
          v115 = (unsigned __int64)(v61 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v115;
          v20 = v107;
          goto LABEL_174;
        }
      }
      if ( (unsigned int)v51 <= (unsigned int)v18 )
      {
        v91 = v47 >> 8;
        if ( (unsigned __int8)v45 == (unsigned __int8)v47 && (unsigned int)v91 > (unsigned int)v539 )
        {
          v75 = v555 + v91;
          if ( *(_DWORD *)(v555 + v91) == *(_DWORD *)v39 )
          {
            LODWORD(v51) = v91 + v549;
LABEL_47:
            v55 = v39 + 1;
            v76 = *(_QWORD *)(v39 + 1);
            v77 = (0xCF1BBCDCB7A56463LL * v76) >> v550;
            v78 = (0xCF1BBCDCB7A56463LL * v76) >> v534;
            v79 = *(unsigned int *)(v559 + 4 * v77);
            v80 = *(unsigned int *)(v554 + ((v78 >> 6) & 0x3FFFFFFFFFFFFFCLL));
            *(_DWORD *)(v559 + 4 * v77) = v52;
            if ( (unsigned int)v79 >= (unsigned int)v18 )
            {
              v81 = v10 + v79;
              if ( *(_QWORD *)(v10 + v79) == v76 )
              {
                v82 = (char *)(v39 + 9);
                v83 = (unsigned __int16 *)(v81 + 8);
                if ( v525 <= (unsigned __int64)(v39 + 9) )
                {
                  v85 = (unsigned __int16 *)(v39 + 9);
                  goto LABEL_135;
                }
                if ( *(_QWORD *)v83 == *(_QWORD *)v82 )
                {
                  v84 = 0;
                  v83 = (unsigned __int16 *)(v508 + v79);
                  v85 = (unsigned __int16 *)(v39 + 17);
                  while ( (unsigned __int64)v85 < v525 )
                  {
                    v87 = *(_QWORD *)v83;
                    v83 += 4;
                    v86 = v87;
                    v89 = *(_QWORD *)v85;
                    v85 += 4;
                    v88 = v89;
                    v84 += 8;
                    if ( v86 != v89 )
                    {
                      v90 = v84 + (__clz(__rbit64(v88 ^ v86)) >> 3);
                      goto LABEL_155;
                    }
                  }
LABEL_135:
                  if ( (unsigned __int64)v85 < v520 && *(_DWORD *)v83 == *(_DWORD *)v85 )
                  {
                    v83 += 2;
                    v85 += 2;
                  }
                  if ( (unsigned __int64)v85 < v516 && *v83 == *v85 )
                  {
                    ++v83;
                    ++v85;
                  }
                  if ( (unsigned __int64)v85 < v11 && *(unsigned __int8 *)v83 == *(unsigned __int8 *)v85 )
                    v85 = (unsigned __int16 *)((char *)v85 + 1);
                  v90 = (char *)v85 - v82;
                }
                else
                {
                  v90 = __clz(__rbit64(*(_QWORD *)v82 ^ *(_QWORD *)v83)) >> 3;
                }
LABEL_155:
                v106 = v90 + 8;
                v107 = (unsigned int)((_DWORD)v55 - v81);
                if ( v55 <= v5 || (unsigned int)v79 <= (unsigned int)v18 )
                  goto LABEL_162;
                v127 = (unsigned __int8 *)(v512 + v79);
                while ( *v39 == *v127 )
                {
                  ++v106;
                  v108 = v39 - 1;
                  if ( v39 > v5 )
                  {
                    --v39;
                    v74 = (unsigned __int64)v127-- > v561;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_161;
                }
LABEL_194:
                v55 = v39 + 1;
                goto LABEL_162;
              }
            }
            v100 = v80 >> 8;
            if ( (unsigned __int8)v78 == (unsigned __int8)v80 && (unsigned int)v100 > (unsigned int)v539 )
            {
              v124 = (_QWORD *)(v555 + (v80 >> 8));
              if ( *v124 == v76 )
              {
                v106 = sub_1004ECFC8(v39 + 9, v124 + 1, v11, v556, v561) + 8;
                v107 = v52 - v549 - (unsigned int)v100;
                if ( v55 <= v5 )
                {
                  LODWORD(v18) = v557;
                  v49 = (_DWORD)v39 - v10;
                  goto LABEL_162;
                }
                v125 = (unsigned __int8 *)(v504 + v100);
                LODWORD(v18) = v557;
                v49 = (_DWORD)v39 - v10;
                while ( *v39 == *v125 )
                {
                  ++v106;
                  v108 = v39 - 1;
                  if ( v39 > v5 )
                  {
                    --v39;
                    v74 = (unsigned __int64)v125-- > v529;
                    if ( v74 )
                      continue;
                  }
                  goto LABEL_161;
                }
                goto LABEL_194;
              }
            }
            v102 = (char *)(v39 + 4);
            v103 = (unsigned __int16 *)(v75 + 4);
            if ( (unsigned int)v51 < (unsigned int)v18 )
            {
              v104 = v75;
              v105 = sub_1004ECFC8(v102, v103, v11, v556, v561);
              v49 = (_DWORD)v39 - v10;
              v106 = v105 + 4;
              v107 = (unsigned int)((_DWORD)v39 - v10 - v51);
              if ( v39 <= v5 || v104 <= v529 )
                goto LABEL_88;
              v108 = v39 - 1;
              v109 = (unsigned __int8 *)(v104 - 1);
              LODWORD(v18) = v557;
              while ( *v108 == *v109 )
              {
                ++v106;
                v110 = v108 - 1;
                if ( v108 > v5 )
                {
                  --v108;
                  v74 = (unsigned __int64)v109-- > v529;
                  if ( v74 )
                    continue;
                }
                goto LABEL_152;
              }
              goto LABEL_161;
            }
            if ( v525 <= (unsigned __int64)v102 )
            {
              v117 = (unsigned __int16 *)(v39 + 4);
              goto LABEL_99;
            }
            if ( *(_QWORD *)v103 == *(_QWORD *)v102 )
            {
              v116 = 0;
              v103 = (unsigned __int16 *)(v75 + 12);
              v117 = (unsigned __int16 *)(v39 + 12);
              while ( (unsigned __int64)v117 < v525 )
              {
                v119 = *(_QWORD *)v103;
                v103 += 4;
                v118 = v119;
                v121 = *(_QWORD *)v117;
                v117 += 4;
                v120 = v121;
                v116 += 8;
                if ( v118 != v121 )
                {
                  v122 = v116 + (__clz(__rbit64(v120 ^ v118)) >> 3);
                  goto LABEL_146;
                }
              }
LABEL_99:
              if ( (unsigned __int64)v117 < v520 && *(_DWORD *)v103 == *(_DWORD *)v117 )
              {
                v103 += 2;
                v117 += 2;
              }
              if ( (unsigned __int64)v117 < v516 && *v103 == *v117 )
              {
                ++v103;
                ++v117;
              }
              if ( (unsigned __int64)v117 < v11 && *(unsigned __int8 *)v103 == *(unsigned __int8 *)v117 )
                v117 = (unsigned __int16 *)((char *)v117 + 1);
              v122 = (char *)v117 - v102;
            }
            else
            {
              v122 = __clz(__rbit64(*(_QWORD *)v102 ^ *(_QWORD *)v103)) >> 3;
            }
LABEL_146:
            v106 = v122 + 4;
            v107 = (unsigned int)((_DWORD)v39 - v75);
            if ( v39 > v5 && v75 > v561 )
            {
              v108 = v39 - 1;
              v126 = (unsigned __int8 *)(v75 - 1);
              while ( *v108 == *v126 )
              {
                ++v106;
                v110 = v108 - 1;
                if ( v108 > v5 )
                {
                  --v108;
                  v74 = (unsigned __int64)v126-- > v561;
                  if ( v74 )
                    continue;
                }
LABEL_152:
                v55 = v110 + 1;
                goto LABEL_162;
              }
LABEL_161:
              v55 = v108 + 1;
              goto LABEL_162;
            }
LABEL_153:
            v55 = v39;
            goto LABEL_162;
          }
        }
      }
      else
      {
        v75 = v10 + v51;
        if ( *(_DWORD *)(v10 + v51) == *(_DWORD *)v39 )
          goto LABEL_47;
      }
      _X8 = &v39[(v39 - v5) >> 8];
      v39 = _X8 + 1;
      _X8 += 257;
      __asm { PRFM            #0, [X8] }
LABEL_192:
      v22 = v554;
      v23 = v544;
      if ( (unsigned __int64)v39 >= v560 )
        goto LABEL_754;
    }
    v56 = (_DWORD)v39 - v10;
    if ( (unsigned int)v53 >= (unsigned int)v18 )
      v57 = v11;
    else
      v57 = v556;
    v58 = sub_1004ECFC8(v39 + 5, v54 + 1, v11, v57, v561);
    v59 = v55 - v5;
    v60 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v55 <= v540 )
    {
      *v60 = *(_OWORD *)v5;
      v95 = *(_QWORD *)(a2 + 24);
      if ( (unsigned __int64)v59 <= 0x10 )
      {
        *(_QWORD *)(a2 + 24) = v95 + v59;
        v61 = *(_QWORD *)(a2 + 8);
        LODWORD(v18) = v557;
        v49 = v56;
        goto LABEL_86;
      }
      *(_OWORD *)(v95 + 16) = *((_OWORD *)v5 + 1);
      LODWORD(v18) = v557;
      v49 = v56;
      if ( v59 >= 33 )
      {
        v96 = v95 + v59;
        v97 = (_OWORD *)(v95 + 32);
        v98 = (__int128 *)(v5 + 48);
        do
        {
          *v97 = *(v98 - 1);
          v99 = *v98;
          v98 += 2;
          v97[1] = v99;
          v97 += 2;
        }
        while ( (unsigned __int64)v97 < v96 );
      }
    }
    else
    {
      sub_1004DD840(v60, v5, v55);
      LODWORD(v18) = v557;
      v49 = v56;
    }
    *(_QWORD *)(a2 + 24) += v59;
    v61 = *(_QWORD *)(a2 + 8);
    if ( (unsigned __int64)v59 >= 0x10000 )
    {
      v62 = (unsigned __int64)(v61 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 1;
      *(_DWORD *)(a2 + 76) = v62;
    }
LABEL_86:
    v106 = v58 + 4;
    *(_WORD *)(v61 + 4) = v59;
    *(_DWORD *)v61 = 1;
    v114 = v58 + 1;
    v107 = v20;
    if ( !((unsigned __int64)(v58 + 1) >> 16) )
      goto LABEL_174;
    goto LABEL_87;
  }
LABEL_755:
  *a3 = v20;
  a3[1] = v19;
  return v11 - (_QWORD)v5;
}
