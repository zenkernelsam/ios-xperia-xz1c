// _ZSTD_compressBlock_fast @ 0x1004ee020
unsigned __int64 __fastcall ZSTD_compressBlock_fast(__int64 a1, __int64 a2, unsigned int *a3, char *a4, __int64 a5)
{
  char *v5; // x21
  int v7; // w12
  unsigned int v8; // w13
  __int64 v9; // x28
  unsigned int v10; // w8
  unsigned __int64 v11; // x5
  __int64 v12; // x26
  unsigned __int64 v13; // x16
  int v14; // w8
  unsigned int v15; // w9
  unsigned int v16; // w11
  _BOOL4 v17; // w10
  unsigned int v18; // w8
  _BOOL4 v19; // w14
  __int64 v20; // x19
  unsigned __int64 v21; // x4
  unsigned int v22; // w1
  unsigned int v23; // w17
  char *v24; // x10
  int v25; // w8
  _BOOL4 v26; // w15
  int v27; // w9
  unsigned int v28; // w14
  __int64 v29; // x22
  __int64 v30; // x8
  char *v31; // x9
  char *v32; // x11
  unsigned __int64 v33; // x2
  int v34; // w20
  unsigned __int64 v35; // x5
  unsigned __int64 v36; // x3
  unsigned __int64 v37; // x16
  __int64 v38; // x1
  char *v39; // x23
  char *v40; // x15
  unsigned __int64 v41; // x13
  unsigned int v42; // w14
  char *v43; // x12
  unsigned __int64 v45; // x1
  int v46; // w9
  unsigned int v47; // w27
  _DWORD *v48; // x9
  __int64 v49; // x9
  _DWORD *v50; // x10
  unsigned __int64 v51; // x10
  _BOOL8 v58; // x10
  __int64 v59; // x24
  int v60; // w13
  unsigned __int8 *v61; // x11
  int v62; // w14
  __int64 v63; // x25
  unsigned int v64; // w10
  unsigned __int8 *v65; // x10
  unsigned __int8 *v66; // x9
  unsigned __int8 *v67; // x12
  unsigned __int8 *v68; // x11
  char *v69; // x8
  unsigned __int8 *v70; // x10
  __int64 v71; // x12
  char *v72; // x9
  __int64 v73; // x11
  __int64 v74; // t1
  __int64 v75; // x13
  __int64 v76; // t1
  unsigned __int64 v77; // x11
  __int64 v78; // x12
  _OWORD *v79; // x0
  char *v80; // x1
  int v81; // w21
  __int64 v82; // x8
  __int64 v83; // x9
  unsigned __int64 v84; // x8
  _OWORD *v85; // x9
  __int128 *v86; // x10
  __int128 v87; // t1
  unsigned __int64 v88; // x9
  unsigned __int64 v89; // x10
  __int64 v90; // x12
  __int64 v91; // x0
  char *v92; // x8
  char *v93; // x10
  __int64 v94; // x11
  _DWORD *v95; // x9
  __int64 v96; // x12
  __int64 v97; // t1
  __int64 v98; // x13
  __int64 v99; // t1
  unsigned __int64 v100; // x23
  _OWORD *v101; // x0
  unsigned __int64 v102; // x27
  __int64 v103; // x8
  unsigned __int64 v104; // x10
  unsigned __int64 v105; // x11
  unsigned __int64 v106; // x9
  unsigned __int64 v107; // x2
  int v108; // w20
  unsigned __int64 v109; // x5
  unsigned __int64 v110; // x3
  unsigned __int64 v111; // x16
  __int64 v112; // x1
  char *v113; // x23
  char *v114; // x15
  unsigned __int64 v115; // x13
  unsigned int v116; // w14
  char *v117; // x12
  unsigned __int64 v119; // x11
  int v120; // w9
  unsigned int v121; // w27
  __int64 v122; // x10
  unsigned __int64 v123; // x10
  _BOOL8 v126; // x10
  __int64 v127; // x24
  int v128; // w13
  unsigned __int8 *v129; // x9
  int v130; // w14
  unsigned int v131; // w11
  unsigned __int8 *v132; // x11
  unsigned __int8 *v133; // x9
  unsigned __int8 *v134; // x12
  unsigned __int8 *v135; // x10
  char *v136; // x8
  unsigned __int8 *v137; // x10
  __int64 v138; // x10
  __int64 v139; // x11
  char *v140; // x9
  __int64 v141; // x12
  __int64 v142; // t1
  __int64 v143; // x13
  __int64 v144; // t1
  unsigned __int64 v145; // x11
  __int64 v146; // x12
  _OWORD *v147; // x0
  char *v148; // x1
  int v149; // w21
  __int64 v150; // x8
  __int64 v151; // x9
  unsigned __int64 v152; // x8
  _OWORD *v153; // x9
  __int128 *v154; // x10
  __int128 v155; // t1
  unsigned __int64 v156; // x9
  unsigned __int64 v157; // x10
  __int64 v158; // x0
  char *v159; // x8
  char *v160; // x10
  __int64 v161; // x11
  _DWORD *v162; // x9
  __int64 v163; // x12
  __int64 v164; // t1
  __int64 v165; // x13
  __int64 v166; // t1
  unsigned __int64 v167; // x23
  _OWORD *v168; // x0
  unsigned __int64 v169; // x27
  __int64 v170; // x8
  unsigned __int64 v171; // x10
  unsigned __int64 v172; // x11
  unsigned __int64 v173; // x9
  unsigned __int64 v174; // x2
  int v175; // w20
  unsigned __int64 v176; // x5
  unsigned __int64 v177; // x3
  unsigned __int64 v178; // x16
  __int64 v179; // x1
  char *v180; // x23
  char *v181; // x15
  unsigned __int64 v182; // x13
  unsigned int v183; // w14
  char *v184; // x12
  unsigned __int64 v186; // x1
  int v187; // w9
  unsigned int v188; // w27
  _DWORD *v189; // x9
  __int64 v190; // x9
  _DWORD *v191; // x10
  unsigned __int64 v192; // x10
  _BOOL8 v195; // x10
  __int64 v196; // x24
  int v197; // w13
  unsigned __int8 *v198; // x11
  int v199; // w14
  unsigned int v200; // w10
  unsigned __int8 *v201; // x10
  unsigned __int8 *v202; // x9
  unsigned __int8 *v203; // x12
  unsigned __int8 *v204; // x11
  char *v205; // x8
  unsigned __int8 *v206; // x10
  __int64 v207; // x12
  char *v208; // x9
  __int64 v209; // x11
  __int64 v210; // t1
  __int64 v211; // x13
  __int64 v212; // t1
  unsigned __int64 v213; // x11
  __int64 v214; // x12
  _OWORD *v215; // x0
  char *v216; // x1
  int v217; // w21
  __int64 v218; // x8
  __int64 v219; // x9
  unsigned __int64 v220; // x8
  _OWORD *v221; // x9
  __int128 *v222; // x10
  __int128 v223; // t1
  unsigned __int64 v224; // x9
  unsigned __int64 v225; // x10
  __int64 v226; // x0
  char *v227; // x8
  char *v228; // x10
  __int64 v229; // x11
  _DWORD *v230; // x9
  __int64 v231; // x12
  __int64 v232; // t1
  __int64 v233; // x13
  __int64 v234; // t1
  unsigned __int64 v235; // x23
  _OWORD *v236; // x0
  unsigned __int64 v237; // x27
  __int64 v238; // x8
  unsigned __int64 v239; // x10
  unsigned __int64 v240; // x11
  unsigned __int64 v241; // x9
  unsigned __int64 v242; // x2
  int v243; // w20
  unsigned __int64 v244; // x5
  unsigned __int64 v245; // x3
  unsigned __int64 v246; // x16
  __int64 v247; // x1
  char *v248; // x23
  char *v249; // x15
  unsigned __int64 v250; // x13
  unsigned int v251; // w14
  char *v252; // x12
  unsigned __int64 v254; // x11
  int v255; // w9
  unsigned int v256; // w27
  __int64 v257; // x10
  unsigned __int64 v258; // x10
  _BOOL8 v261; // x10
  __int64 v262; // x24
  int v263; // w13
  unsigned __int8 *v264; // x9
  int v265; // w14
  unsigned int v266; // w11
  unsigned __int8 *v267; // x11
  unsigned __int8 *v268; // x9
  unsigned __int8 *v269; // x12
  unsigned __int8 *v270; // x10
  char *v271; // x8
  unsigned __int8 *v272; // x10
  __int64 v273; // x10
  __int64 v274; // x11
  char *v275; // x9
  __int64 v276; // x12
  __int64 v277; // t1
  __int64 v278; // x13
  __int64 v279; // t1
  unsigned __int64 v280; // x11
  __int64 v281; // x12
  _OWORD *v282; // x0
  char *v283; // x1
  int v284; // w21
  __int64 v285; // x8
  __int64 v286; // x9
  unsigned __int64 v287; // x8
  _OWORD *v288; // x9
  __int128 *v289; // x10
  __int128 v290; // t1
  unsigned __int64 v291; // x9
  unsigned __int64 v292; // x10
  __int64 v293; // x0
  char *v294; // x8
  char *v295; // x10
  __int64 v296; // x11
  _DWORD *v297; // x9
  __int64 v298; // x12
  __int64 v299; // t1
  __int64 v300; // x13
  __int64 v301; // t1
  unsigned __int64 v302; // x23
  _OWORD *v303; // x0
  unsigned __int64 v304; // x27
  __int64 v305; // x8
  unsigned __int64 v306; // x10
  unsigned __int64 v307; // x11
  unsigned __int64 v308; // x9
  unsigned __int64 v309; // x2
  int v310; // w20
  unsigned __int64 v311; // x5
  unsigned __int64 v312; // x3
  unsigned __int64 v313; // x16
  __int64 v314; // x1
  char *v315; // x23
  char *v316; // x15
  unsigned __int64 v317; // x13
  unsigned int v318; // w14
  char *v319; // x12
  unsigned __int64 v321; // x1
  int v322; // w9
  unsigned int v323; // w27
  _DWORD *v324; // x9
  __int64 v325; // x9
  _DWORD *v326; // x10
  unsigned __int64 v327; // x10
  _BOOL8 v330; // x10
  __int64 v331; // x24
  int v332; // w13
  unsigned __int8 *v333; // x11
  int v334; // w14
  unsigned int v335; // w10
  unsigned __int8 *v336; // x10
  unsigned __int8 *v337; // x9
  unsigned __int8 *v338; // x12
  unsigned __int8 *v339; // x11
  char *v340; // x8
  unsigned __int8 *v341; // x10
  __int64 v342; // x12
  char *v343; // x9
  __int64 v344; // x11
  __int64 v345; // t1
  __int64 v346; // x13
  __int64 v347; // t1
  unsigned __int64 v348; // x11
  __int64 v349; // x12
  _OWORD *v350; // x0
  char *v351; // x1
  int v352; // w21
  __int64 v353; // x8
  __int64 v354; // x9
  unsigned __int64 v355; // x8
  _OWORD *v356; // x9
  __int128 *v357; // x10
  __int128 v358; // t1
  unsigned __int64 v359; // x9
  unsigned __int64 v360; // x10
  __int64 v361; // x0
  char *v362; // x8
  char *v363; // x10
  __int64 v364; // x11
  _DWORD *v365; // x9
  __int64 v366; // x12
  __int64 v367; // t1
  __int64 v368; // x13
  __int64 v369; // t1
  unsigned __int64 v370; // x23
  _OWORD *v371; // x0
  unsigned __int64 v372; // x27
  __int64 v373; // x8
  unsigned __int64 v374; // x10
  unsigned __int64 v375; // x11
  unsigned __int64 v376; // x9
  unsigned __int64 v377; // x2
  int v378; // w20
  unsigned __int64 v379; // x5
  unsigned __int64 v380; // x3
  unsigned __int64 v381; // x16
  __int64 v382; // x1
  char *v383; // x23
  char *v384; // x15
  unsigned __int64 v385; // x13
  unsigned int v386; // w14
  char *v387; // x12
  unsigned __int64 v389; // x11
  int v390; // w9
  unsigned int v391; // w27
  __int64 v392; // x10
  unsigned __int64 v393; // x10
  _BOOL8 v396; // x10
  __int64 v397; // x24
  int v398; // w13
  unsigned __int8 *v399; // x9
  int v400; // w14
  unsigned int v401; // w11
  unsigned __int8 *v402; // x11
  unsigned __int8 *v403; // x9
  unsigned __int8 *v404; // x12
  unsigned __int8 *v405; // x10
  char *v406; // x8
  unsigned __int8 *v407; // x10
  __int64 v408; // x10
  __int64 v409; // x11
  char *v410; // x9
  __int64 v411; // x12
  __int64 v412; // t1
  __int64 v413; // x13
  __int64 v414; // t1
  unsigned __int64 v415; // x11
  __int64 v416; // x12
  _OWORD *v417; // x0
  char *v418; // x1
  int v419; // w21
  __int64 v420; // x8
  __int64 v421; // x9
  unsigned __int64 v422; // x8
  _OWORD *v423; // x9
  __int128 *v424; // x10
  __int128 v425; // t1
  unsigned __int64 v426; // x9
  unsigned __int64 v427; // x10
  __int64 v428; // x0
  char *v429; // x8
  char *v430; // x10
  __int64 v431; // x11
  _DWORD *v432; // x9
  __int64 v433; // x12
  __int64 v434; // t1
  __int64 v435; // x13
  __int64 v436; // t1
  unsigned __int64 v437; // x23
  _OWORD *v438; // x0
  unsigned __int64 v439; // x27
  __int64 v440; // x8
  unsigned __int64 v441; // x10
  unsigned __int64 v442; // x11
  unsigned __int64 v443; // x9
  int v444; // w24
  unsigned __int64 v445; // x5
  unsigned __int64 v446; // x3
  unsigned __int64 v447; // x16
  int v448; // w1
  char *v449; // x23
  char *v450; // x15
  __int64 v451; // x13
  unsigned int v452; // w14
  char *v453; // x12
  __int64 v455; // x1
  int v456; // w9
  unsigned int v457; // w27
  int v458; // w11
  _DWORD *v459; // x9
  __int64 v460; // x9
  _DWORD *v461; // x10
  unsigned __int64 v462; // x10
  _BOOL8 v465; // x10
  __int64 v466; // x20
  int v467; // w13
  unsigned __int8 *v468; // x11
  int v469; // w14
  unsigned int v470; // w10
  unsigned __int8 *v471; // x10
  unsigned __int8 *v472; // x9
  unsigned __int8 *v473; // x12
  unsigned __int8 *v474; // x11
  char *v475; // x8
  unsigned __int8 *v476; // x10
  __int64 v477; // x12
  char *v478; // x9
  __int64 v479; // x11
  __int64 v480; // t1
  __int64 v481; // x13
  __int64 v482; // t1
  unsigned __int64 v483; // x11
  __int64 v484; // x12
  _OWORD *v485; // x0
  char *v486; // x1
  int v487; // w21
  __int64 v488; // x8
  __int64 v489; // x9
  unsigned __int64 v490; // x8
  _OWORD *v491; // x9
  __int128 *v492; // x10
  __int128 v493; // t1
  unsigned __int64 v494; // x9
  unsigned __int64 v495; // x10
  __int64 v496; // x0
  char *v497; // x9
  char *v498; // x11
  __int64 v499; // x12
  _DWORD *v500; // x10
  __int64 v501; // x13
  __int64 v502; // t1
  __int64 v503; // x14
  __int64 v504; // t1
  unsigned __int64 v505; // x20
  _OWORD *v506; // x0
  __int64 v507; // x8
  unsigned __int64 v508; // x10
  unsigned __int64 v509; // x11
  unsigned __int64 v510; // x9
  int v511; // w20
  unsigned __int64 v512; // x5
  unsigned __int64 v513; // x3
  unsigned __int64 v514; // x16
  int v515; // w1
  char *v516; // x23
  char *v517; // x15
  __int64 v518; // x13
  unsigned int v519; // w14
  char *v520; // x12
  __int64 v522; // x11
  int v523; // w1
  unsigned int v524; // w27
  int v525; // w9
  __int64 v526; // x10
  unsigned __int64 v527; // x10
  _BOOL8 v530; // x10
  __int64 v531; // x24
  int v532; // w13
  unsigned __int8 *v533; // x9
  int v534; // w14
  unsigned int v535; // w11
  unsigned __int8 *v536; // x11
  unsigned __int8 *v537; // x9
  unsigned __int8 *v538; // x12
  unsigned __int8 *v539; // x10
  char *v540; // x8
  unsigned __int8 *v541; // x10
  __int64 v542; // x10
  __int64 v543; // x11
  char *v544; // x9
  __int64 v545; // x12
  __int64 v546; // t1
  __int64 v547; // x13
  __int64 v548; // t1
  unsigned __int64 v549; // x11
  __int64 v550; // x12
  _OWORD *v551; // x0
  char *v552; // x1
  int v553; // w21
  __int64 v554; // x8
  __int64 v555; // x9
  unsigned __int64 v556; // x8
  _OWORD *v557; // x9
  __int128 *v558; // x10
  __int128 v559; // t1
  unsigned __int64 v560; // x9
  unsigned __int64 v561; // x10
  __int64 v562; // x0
  char *v563; // x9
  char *v564; // x11
  __int64 v565; // x12
  _DWORD *v566; // x10
  __int64 v567; // x13
  __int64 v568; // t1
  __int64 v569; // x14
  __int64 v570; // t1
  unsigned __int64 v571; // x23
  _OWORD *v572; // x0
  __int64 v573; // x8
  unsigned __int64 v574; // x10
  unsigned __int64 v575; // x11
  unsigned __int64 v576; // x9
  unsigned int v577; // w9
  unsigned int v578; // w8
  bool v579; // cc
  __int64 v581; // [xsp+10h] [xbp-D0h]
  __int64 v582; // [xsp+10h] [xbp-D0h]
  __int64 v583; // [xsp+10h] [xbp-D0h]
  __int64 v584; // [xsp+10h] [xbp-D0h]
  __int64 v585; // [xsp+10h] [xbp-D0h]
  __int64 v586; // [xsp+10h] [xbp-D0h]
  __int64 v587; // [xsp+10h] [xbp-D0h]
  __int64 v588; // [xsp+10h] [xbp-D0h]
  unsigned __int64 v589; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v590; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v591; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v592; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v593; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v594; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v595; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v596; // [xsp+18h] [xbp-C8h]
  unsigned __int64 v597; // [xsp+20h] [xbp-C0h]
  unsigned __int64 v598; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v599; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v600; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v601; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v602; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v603; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v604; // [xsp+28h] [xbp-B8h]
  unsigned __int64 v605; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v606; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v607; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v608; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v609; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v610; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v611; // [xsp+30h] [xbp-B0h]
  unsigned __int64 v612; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v613; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v614; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v615; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v616; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v617; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v618; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v619; // [xsp+38h] [xbp-A8h]
  unsigned __int64 v620; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v621; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v622; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v623; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v624; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v625; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v626; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v627; // [xsp+40h] [xbp-A0h]
  unsigned __int64 v628; // [xsp+50h] [xbp-90h]
  unsigned int v629; // [xsp+5Ch] [xbp-84h]
  unsigned int v630; // [xsp+60h] [xbp-80h]
  unsigned int v631; // [xsp+64h] [xbp-7Ch]
  unsigned __int64 v633; // [xsp+70h] [xbp-70h]
  unsigned __int64 v634; // [xsp+78h] [xbp-68h]
  __int64 v635; // [xsp+80h] [xbp-60h]
  unsigned __int64 v636; // [xsp+88h] [xbp-58h]

  v5 = a4;
  v7 = *(_DWORD *)(a1 + 272);
  v8 = *(_DWORD *)(a1 + 256);
  v9 = *(_QWORD *)(a1 + 112);
  v10 = *(_DWORD *)(a1 + 276);
  if ( v10 <= 1 )
    v10 = 1;
  v11 = v10 + 1;
  v12 = *(_QWORD *)(a1 + 8);
  v13 = (unsigned __int64)&a4[a5];
  v14 = (_DWORD)a4 + a5 - v12;
  v15 = 1 << v8;
  v16 = *(_DWORD *)(a1 + 24);
  v17 = v14 - v16 > 1 << v8;
  v18 = v14 - (1 << v8);
  v19 = *(_DWORD *)(a1 + 40) == 0;
  if ( v19 && v17 )
    v20 = v18;
  else
    v20 = v16;
  v21 = v13 - 8;
  v23 = *a3;
  v22 = a3[1];
  v628 = v12 + v20;
  if ( (char *)(v12 + v20) == a4 )
    v24 = a4 + 1;
  else
    v24 = a4;
  v25 = (_DWORD)v24 - v12;
  v26 = (_DWORD)v24 - (_DWORD)v12 - v16 > v15;
  v27 = (_DWORD)v24 - v12 - v15;
  if ( !v19 || !v26 )
    v27 = *(_DWORD *)(a1 + 24);
  v28 = v25 - v27;
  if ( v22 <= v25 - v27 )
    v29 = v22;
  else
    v29 = 0;
  if ( v23 <= v28 )
    v30 = v23;
  else
    v30 = 0;
  v633 = v11;
  v31 = &v24[v11];
  v32 = &v24[v11 + 1];
  v635 = a2;
  v636 = v13;
  v634 = v13 - 8;
  v630 = a3[1];
  v631 = *a3;
  v629 = v28;
  if ( v8 > 0x12 )
  {
    if ( v7 != 5 )
    {
      if ( v7 != 6 )
      {
        if ( v7 == 7 )
        {
          if ( (unsigned __int64)v32 >= v21 )
            goto LABEL_809;
          v107 = 0xCF1BBCDCBFA56300LL;
          v108 = 64 - *(_DWORD *)(a1 + 264);
          v109 = v13 - 7;
          v621 = v13 - 3;
          v606 = v13 - 7;
          v613 = v13 - 1;
          v110 = v13 - 32;
          v111 = v633;
          v599 = v110;
          while ( 1 )
          {
            v113 = v24 + 1;
            v112 = *(_QWORD *)(v24 + 1);
            v114 = v24 + 128;
            v115 = (*(_QWORD *)v24 * v107) >> v108;
            v116 = *(_DWORD *)(v9 + 4 * v115);
            while ( 1 )
            {
              v117 = v31;
              _X0 = v32;
              v119 = (v112 * v107) >> v108;
              v120 = *(_DWORD *)&v31[-(unsigned int)v30];
              v121 = (_DWORD)v24 - v12;
              *(_DWORD *)(v9 + 4 * v115) = (_DWORD)v24 - v12;
              if ( (_DWORD)v30 && *(_DWORD *)v117 == v120 )
              {
                v126 = *(v117 - 1) == v117[-(unsigned int)v30 - 1];
                if ( *(v117 - 1) == v117[-(unsigned int)v30 - 1] )
                  v127 = 5;
                else
                  v127 = 4;
                v128 = (_DWORD)v113 - v12;
                v113 = &v117[-v126];
                v129 = (unsigned __int8 *)&v117[-(unsigned int)v30 - v126];
                *(_DWORD *)(v9 + 4 * v119) = v128;
                v130 = 1;
                v63 = v30;
                goto LABEL_155;
              }
              if ( v116 >= (unsigned int)v20 && *(_DWORD *)v24 == *(_DWORD *)(v12 + v116) )
              {
                LODWORD(v117) = (_DWORD)v113;
                v115 = (v112 * v107) >> v108;
                v113 = v24;
                v122 = v116;
                goto LABEL_144;
              }
              v122 = *(unsigned int *)(v9 + 4 * v119);
              v115 = (*(_QWORD *)v117 * v107) >> v108;
              v121 = (_DWORD)v113 - v12;
              *(_DWORD *)(v9 + 4 * v119) = (_DWORD)v113 - v12;
              if ( (unsigned int)v122 >= (unsigned int)v20 && *(_DWORD *)v113 == *(_DWORD *)(v12 + v122) )
                break;
              v116 = *(_DWORD *)(v9 + 4 * v115);
              v112 = *(_QWORD *)_X0;
              v31 = &v117[v111];
              if ( &v117[v111] >= v114 )
              {
                v123 = v111 + 1;
                __asm
                {
                  PRFM            #0, [X0,#0x40]
                  PRFM            #0, [X0,#0x80]
                }
                v114 += 128;
              }
              else
              {
                v123 = v111;
              }
              v32 = &_X0[v111];
              v111 = v123;
              v113 = _X0;
              v24 = v117;
              if ( (unsigned __int64)v32 >= v21 )
                goto LABEL_809;
            }
            v116 = v122;
            v131 = v122;
            if ( v111 < 5 )
            {
LABEL_144:
              *(_DWORD *)(v9 + 4 * v115) = (_DWORD)v117 - v12;
              v131 = v116;
            }
            v129 = (unsigned __int8 *)(v12 + v122);
            v63 = (unsigned int)((_DWORD)v113 - (v12 + v122));
            v130 = v63 + 3;
            if ( v131 <= (unsigned int)v20 || v113 <= v5 )
            {
              v29 = v30;
              v127 = 4;
            }
            else
            {
              v132 = (unsigned __int8 *)(v113 - 1);
              v133 = (unsigned __int8 *)(v12 - 1 + v122);
              v127 = 4;
              while ( *v132 == *v133 )
              {
                ++v127;
                v134 = v132 - 1;
                v135 = v133 - 1;
                if ( v132 > (unsigned __int8 *)v5 )
                {
                  --v132;
                  v579 = (unsigned __int64)v133-- > v628;
                  if ( v579 )
                    continue;
                }
                v113 = (char *)(v134 + 1);
                v129 = v135 + 1;
                goto LABEL_154;
              }
              v113 = (char *)(v132 + 1);
              v129 = v133 + 1;
LABEL_154:
              v29 = v30;
            }
LABEL_155:
            v136 = &v113[v127];
            v137 = &v129[v127];
            if ( v109 <= (unsigned __int64)&v113[v127] )
            {
              v140 = &v113[v127];
LABEL_162:
              if ( (unsigned __int64)v140 < v621 && *(_DWORD *)v137 == *(_DWORD *)v140 )
              {
                v137 += 4;
                v140 += 4;
              }
              if ( (unsigned __int64)v140 < v613 && *(unsigned __int16 *)v137 == *(unsigned __int16 *)v140 )
              {
                v137 += 2;
                v140 += 2;
              }
              if ( (unsigned __int64)v140 < v636 && *v137 == (unsigned __int8)*v140 )
                ++v140;
              v145 = v140 - v136;
            }
            else
            {
              v138 = *(_QWORD *)v137;
              if ( v138 == *(_QWORD *)v136 )
              {
                v139 = 0;
                v137 = &v129[v127 + 8];
                v140 = &v113[v127 + 8];
                do
                {
                  if ( (unsigned __int64)v140 >= v109 )
                    goto LABEL_162;
                  v142 = *(_QWORD *)v137;
                  v137 += 8;
                  v141 = v142;
                  v144 = *(_QWORD *)v140;
                  v140 += 8;
                  v143 = v144;
                  v139 += 8;
                }
                while ( v141 == v144 );
                v145 = v139 + (__clz(__rbit64(v143 ^ v141)) >> 3);
              }
              else
              {
                v145 = __clz(__rbit64(*(_QWORD *)v136 ^ v138)) >> 3;
              }
            }
            v146 = v113 - v5;
            v147 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v113 <= v110 )
            {
              *v147 = *(_OWORD *)v5;
              v151 = *(_QWORD *)(a2 + 24);
              if ( (unsigned __int64)v146 <= 0x10 )
              {
                *(_QWORD *)(a2 + 24) = v151 + v146;
                v150 = *(_QWORD *)(a2 + 8);
                goto LABEL_184;
              }
              *(_OWORD *)(v151 + 16) = *((_OWORD *)v5 + 1);
              if ( v146 >= 33 )
              {
                v152 = v151 + v146;
                v153 = (_OWORD *)(v151 + 32);
                v154 = (__int128 *)(v5 + 48);
                do
                {
                  *v153 = *(v154 - 1);
                  v155 = *v154;
                  v154 += 2;
                  v153[1] = v155;
                  v153 += 2;
                }
                while ( (unsigned __int64)v153 < v152 );
              }
            }
            else
            {
              v148 = v5;
              v149 = v130;
              v582 = v146;
              v590 = v145;
              sub_1004DD840(v147, v148, v113);
              v146 = v582;
              v145 = v590;
              v130 = v149;
              v107 = 0xCF1BBCDCBFA56300LL;
              v21 = v634;
              a2 = v635;
            }
            *(_QWORD *)(a2 + 24) += v146;
            v150 = *(_QWORD *)(a2 + 8);
            if ( (unsigned __int64)v146 >= 0x10000 )
            {
              v173 = (unsigned __int64)(v150 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 1;
              *(_DWORD *)(a2 + 76) = v173;
            }
            v110 = v599;
            v109 = v606;
LABEL_184:
            v156 = v145 + v127;
            *(_WORD *)(v150 + 4) = v146;
            *(_DWORD *)v150 = v130;
            v157 = v145 + v127 - 3;
            if ( v157 >= 0x10000 )
            {
              v172 = (unsigned __int64)(v150 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v172;
            }
            *(_WORD *)(v150 + 6) = v157;
            *(_QWORD *)(a2 + 8) = v150 + 8;
            v5 = &v113[v156];
            if ( (unsigned __int64)&v113[v156] <= v21 )
            {
              *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v12 + 2 + v121) * v107) >> v108)) = v121 + 2;
              *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v5 - 2) * v107) >> v108)) = (_DWORD)v5 - 2 - v12;
              if ( (_DWORD)v29 )
              {
                v158 = v63;
                while ( 1 )
                {
                  v63 = v29;
                  v29 = v158;
                  if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
                    break;
                  v159 = v5 + 4;
                  v160 = &v5[-(unsigned int)v63 + 4];
                  if ( v109 <= (unsigned __int64)(v5 + 4) )
                  {
                    v162 = v5 + 4;
LABEL_198:
                    if ( (unsigned __int64)v162 < v621 && *(_DWORD *)v160 == *v162 )
                    {
                      v160 += 4;
                      ++v162;
                    }
                    if ( (unsigned __int64)v162 < v613 && *(unsigned __int16 *)v160 == *(unsigned __int16 *)v162 )
                    {
                      v160 += 2;
                      v162 = (_DWORD *)((char *)v162 + 2);
                    }
                    if ( (unsigned __int64)v162 < v636 && *v160 == *(_BYTE *)v162 )
                      v162 = (_DWORD *)((char *)v162 + 1);
                    v167 = (char *)v162 - v159;
                  }
                  else if ( *(_QWORD *)v160 == *(_QWORD *)v159 )
                  {
                    v161 = 0;
                    v162 = v5 + 12;
                    v160 = &v5[-(unsigned int)v63 + 12];
                    do
                    {
                      if ( (unsigned __int64)v162 >= v109 )
                        goto LABEL_198;
                      v164 = *(_QWORD *)v160;
                      v160 += 8;
                      v163 = v164;
                      v166 = *(_QWORD *)v162;
                      v162 += 2;
                      v165 = v166;
                      v161 += 8;
                    }
                    while ( v163 == v166 );
                    v167 = v161 + (__clz(__rbit64(v165 ^ v163)) >> 3);
                  }
                  else
                  {
                    v167 = __clz(__rbit64(*(_QWORD *)v159 ^ *(_QWORD *)v160)) >> 3;
                  }
                  *(_DWORD *)(v9 + 4 * ((*(_QWORD *)v5 * v107) >> v108)) = (_DWORD)v5 - v12;
                  v168 = *(_OWORD **)(a2 + 24);
                  if ( (unsigned __int64)v5 <= v110 )
                  {
                    *v168 = *(_OWORD *)v5;
                  }
                  else
                  {
                    v169 = v107;
                    sub_1004DD840(v168, v5, v5);
                    v110 = v599;
                    v109 = v606;
                    v107 = v169;
                    v21 = v634;
                    a2 = v635;
                  }
                  v170 = *(_QWORD *)(a2 + 8);
                  *(_WORD *)(v170 + 4) = 0;
                  *(_DWORD *)v170 = 1;
                  if ( v167 + 1 >= 0x10000 )
                  {
                    v171 = (unsigned __int64)(v170 - *(_QWORD *)a2) >> 3;
                    *(_DWORD *)(a2 + 72) = 2;
                    *(_DWORD *)(a2 + 76) = v171;
                  }
                  v5 += v167 + 4;
                  *(_WORD *)(v170 + 6) = v167 + 1;
                  *(_QWORD *)(a2 + 8) = v170 + 8;
                  v158 = v63;
                  v90 = v29;
                  if ( (unsigned __int64)v5 > v21 )
                    goto LABEL_218;
                }
                v90 = v63;
                v63 = v158;
              }
              else
              {
                v90 = 0;
              }
            }
            else
            {
              v90 = v29;
            }
LABEL_218:
            v111 = v633;
            v31 = &v5[v633];
            v32 = &v5[v633 + 1];
            v24 = v5;
            v30 = v63;
            v29 = v90;
            if ( (unsigned __int64)v32 >= v21 )
              goto LABEL_810;
          }
        }
        if ( (unsigned __int64)v32 >= v21 )
          goto LABEL_809;
        v511 = 32 - *(_DWORD *)(a1 + 264);
        v512 = v13 - 7;
        v627 = v13 - 3;
        v611 = v13 - 7;
        v619 = v13 - 1;
        v513 = v13 - 32;
        v514 = v633;
        v604 = v513;
        while ( 1 )
        {
          v516 = v24 + 1;
          v515 = *(_DWORD *)(v24 + 1);
          v517 = v24 + 128;
          v518 = (unsigned int)(-1640531535 * *(_DWORD *)v24) >> v511;
          v519 = *(_DWORD *)(v9 + 4LL * (unsigned int)v518);
          while ( 1 )
          {
            v520 = v31;
            _X0 = v32;
            v522 = (unsigned int)(-1640531535 * v515) >> v511;
            v523 = *(_DWORD *)&v31[-(unsigned int)v30];
            v524 = (_DWORD)v24 - v12;
            *(_DWORD *)(v9 + 4 * v518) = (_DWORD)v24 - v12;
            v525 = *(_DWORD *)v31;
            if ( (_DWORD)v30 && v525 == v523 )
            {
              v530 = *(v520 - 1) == v520[-(unsigned int)v30 - 1];
              if ( *(v520 - 1) == v520[-(unsigned int)v30 - 1] )
                v531 = 5;
              else
                v531 = 4;
              v532 = (_DWORD)v516 - v12;
              v516 = &v520[-v530];
              v533 = (unsigned __int8 *)&v520[-(unsigned int)v30 - v530];
              *(_DWORD *)(v9 + 4 * v522) = v532;
              v534 = 1;
              v63 = v30;
              goto LABEL_744;
            }
            if ( v519 >= (unsigned int)v20 && *(_DWORD *)v24 == *(_DWORD *)(v12 + v519) )
            {
              LODWORD(v520) = (_DWORD)v516;
              v518 = v522;
              v516 = v24;
              v526 = v519;
              goto LABEL_733;
            }
            v526 = *(unsigned int *)(v9 + 4 * v522);
            v518 = (unsigned int)(-1640531535 * v525) >> v511;
            v524 = (_DWORD)v516 - v12;
            *(_DWORD *)(v9 + 4 * v522) = (_DWORD)v516 - v12;
            if ( (unsigned int)v526 >= (unsigned int)v20 && *(_DWORD *)v516 == *(_DWORD *)(v12 + v526) )
              break;
            v519 = *(_DWORD *)(v9 + 4 * v518);
            v515 = *(_DWORD *)_X0;
            v31 = &v520[v514];
            if ( &v520[v514] >= v517 )
            {
              v527 = v514 + 1;
              __asm
              {
                PRFM            #0, [X0,#0x40]
                PRFM            #0, [X0,#0x80]
              }
              v517 += 128;
            }
            else
            {
              v527 = v514;
            }
            v32 = &_X0[v514];
            v514 = v527;
            v516 = _X0;
            v24 = v520;
            if ( (unsigned __int64)v32 >= v21 )
              goto LABEL_809;
          }
          v519 = v526;
          v535 = v526;
          if ( v514 < 5 )
          {
LABEL_733:
            *(_DWORD *)(v9 + 4 * v518) = (_DWORD)v520 - v12;
            v535 = v519;
          }
          v533 = (unsigned __int8 *)(v12 + v526);
          v63 = (unsigned int)((_DWORD)v516 - (v12 + v526));
          v534 = v63 + 3;
          if ( v535 <= (unsigned int)v20 || v516 <= v5 )
          {
            v29 = v30;
            v531 = 4;
          }
          else
          {
            v536 = (unsigned __int8 *)(v516 - 1);
            v537 = (unsigned __int8 *)(v12 - 1 + v526);
            v531 = 4;
            while ( *v536 == *v537 )
            {
              ++v531;
              v538 = v536 - 1;
              v539 = v537 - 1;
              if ( v536 > (unsigned __int8 *)v5 )
              {
                --v536;
                v579 = (unsigned __int64)v537-- > v628;
                if ( v579 )
                  continue;
              }
              v516 = (char *)(v538 + 1);
              v533 = v539 + 1;
              goto LABEL_743;
            }
            v516 = (char *)(v536 + 1);
            v533 = v537 + 1;
LABEL_743:
            v29 = v30;
          }
LABEL_744:
          v540 = &v516[v531];
          v541 = &v533[v531];
          if ( v512 <= (unsigned __int64)&v516[v531] )
          {
            v544 = &v516[v531];
LABEL_751:
            if ( (unsigned __int64)v544 < v627 && *(_DWORD *)v541 == *(_DWORD *)v544 )
            {
              v541 += 4;
              v544 += 4;
            }
            if ( (unsigned __int64)v544 < v619 && *(unsigned __int16 *)v541 == *(unsigned __int16 *)v544 )
            {
              v541 += 2;
              v544 += 2;
            }
            if ( (unsigned __int64)v544 < v636 && *v541 == (unsigned __int8)*v544 )
              ++v544;
            v549 = v544 - v540;
          }
          else
          {
            v542 = *(_QWORD *)v541;
            if ( v542 == *(_QWORD *)v540 )
            {
              v543 = 0;
              v541 = &v533[v531 + 8];
              v544 = &v516[v531 + 8];
              do
              {
                if ( (unsigned __int64)v544 >= v512 )
                  goto LABEL_751;
                v546 = *(_QWORD *)v541;
                v541 += 8;
                v545 = v546;
                v548 = *(_QWORD *)v544;
                v544 += 8;
                v547 = v548;
                v543 += 8;
              }
              while ( v545 == v548 );
              v549 = v543 + (__clz(__rbit64(v547 ^ v545)) >> 3);
            }
            else
            {
              v549 = __clz(__rbit64(*(_QWORD *)v540 ^ v542)) >> 3;
            }
          }
          v550 = v516 - v5;
          v551 = *(_OWORD **)(a2 + 24);
          if ( (unsigned __int64)v516 <= v513 )
          {
            *v551 = *(_OWORD *)v5;
            v555 = *(_QWORD *)(a2 + 24);
            if ( (unsigned __int64)v550 <= 0x10 )
            {
              *(_QWORD *)(a2 + 24) = v555 + v550;
              v554 = *(_QWORD *)(a2 + 8);
              goto LABEL_773;
            }
            *(_OWORD *)(v555 + 16) = *((_OWORD *)v5 + 1);
            if ( v550 >= 33 )
            {
              v556 = v555 + v550;
              v557 = (_OWORD *)(v555 + 32);
              v558 = (__int128 *)(v5 + 48);
              do
              {
                *v557 = *(v558 - 1);
                v559 = *v558;
                v558 += 2;
                v557[1] = v559;
                v557 += 2;
              }
              while ( (unsigned __int64)v557 < v556 );
            }
          }
          else
          {
            v552 = v5;
            v553 = v534;
            v588 = v550;
            v596 = v549;
            sub_1004DD840(v551, v552, v516);
            v550 = v588;
            v549 = v596;
            v534 = v553;
            v21 = v634;
            a2 = v635;
          }
          *(_QWORD *)(a2 + 24) += v550;
          v554 = *(_QWORD *)(a2 + 8);
          if ( (unsigned __int64)v550 >= 0x10000 )
          {
            v576 = (unsigned __int64)(v554 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 1;
            *(_DWORD *)(a2 + 76) = v576;
          }
          v513 = v604;
          v512 = v611;
LABEL_773:
          v560 = v549 + v531;
          *(_WORD *)(v554 + 4) = v550;
          *(_DWORD *)v554 = v534;
          v561 = v549 + v531 - 3;
          if ( v561 >= 0x10000 )
          {
            v575 = (unsigned __int64)(v554 - *(_QWORD *)a2) >> 3;
            *(_DWORD *)(a2 + 72) = 2;
            *(_DWORD *)(a2 + 76) = v575;
          }
          *(_WORD *)(v554 + 6) = v561;
          *(_QWORD *)(a2 + 8) = v554 + 8;
          v5 = &v516[v560];
          if ( (unsigned __int64)&v516[v560] <= v21 )
          {
            *(_DWORD *)(v9 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v12 + 2 + v524)) >> v511)) = v524 + 2;
            *(_DWORD *)(v9 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v5 - 2)) >> v511)) = (_DWORD)v5 - 2 - v12;
            if ( (_DWORD)v29 )
            {
              v562 = v63;
              while ( 1 )
              {
                v63 = v29;
                v29 = v562;
                if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
                  break;
                v563 = v5 + 4;
                v564 = &v5[-(unsigned int)v63 + 4];
                if ( v512 <= (unsigned __int64)(v5 + 4) )
                {
                  v566 = v5 + 4;
LABEL_787:
                  if ( (unsigned __int64)v566 < v627 && *(_DWORD *)v564 == *v566 )
                  {
                    v564 += 4;
                    ++v566;
                  }
                  if ( (unsigned __int64)v566 < v619 && *(unsigned __int16 *)v564 == *(unsigned __int16 *)v566 )
                  {
                    v564 += 2;
                    v566 = (_DWORD *)((char *)v566 + 2);
                  }
                  if ( (unsigned __int64)v566 < v636 && *v564 == *(_BYTE *)v566 )
                    v566 = (_DWORD *)((char *)v566 + 1);
                  v571 = (char *)v566 - v563;
                }
                else if ( *(_QWORD *)v564 == *(_QWORD *)v563 )
                {
                  v565 = 0;
                  v566 = v5 + 12;
                  v564 = &v5[-(unsigned int)v63 + 12];
                  do
                  {
                    if ( (unsigned __int64)v566 >= v512 )
                      goto LABEL_787;
                    v568 = *(_QWORD *)v564;
                    v564 += 8;
                    v567 = v568;
                    v570 = *(_QWORD *)v566;
                    v566 += 2;
                    v569 = v570;
                    v565 += 8;
                  }
                  while ( v567 == v570 );
                  v571 = v565 + (__clz(__rbit64(v569 ^ v567)) >> 3);
                }
                else
                {
                  v571 = __clz(__rbit64(*(_QWORD *)v563 ^ *(_QWORD *)v564)) >> 3;
                }
                *(_DWORD *)(v9 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)v5) >> v511)) = (_DWORD)v5 - v12;
                v572 = *(_OWORD **)(a2 + 24);
                if ( (unsigned __int64)v5 <= v513 )
                {
                  *v572 = *(_OWORD *)v5;
                }
                else
                {
                  sub_1004DD840(v572, v5, v5);
                  v513 = v604;
                  v512 = v611;
                  v21 = v634;
                  a2 = v635;
                }
                v573 = *(_QWORD *)(a2 + 8);
                *(_WORD *)(v573 + 4) = 0;
                *(_DWORD *)v573 = 1;
                if ( v571 + 1 >= 0x10000 )
                {
                  v574 = (unsigned __int64)(v573 - *(_QWORD *)a2) >> 3;
                  *(_DWORD *)(a2 + 72) = 2;
                  *(_DWORD *)(a2 + 76) = v574;
                }
                v5 += v571 + 4;
                *(_WORD *)(v573 + 6) = v571 + 1;
                *(_QWORD *)(a2 + 8) = v573 + 8;
                v562 = v63;
                v90 = v29;
                if ( (unsigned __int64)v5 > v21 )
                  goto LABEL_807;
              }
              v90 = v63;
              v63 = v562;
            }
            else
            {
              v90 = 0;
            }
          }
          else
          {
            v90 = v29;
          }
LABEL_807:
          v514 = v633;
          v31 = &v5[v633];
          v32 = &v5[v633 + 1];
          v24 = v5;
          v30 = v63;
          v29 = v90;
          if ( (unsigned __int64)v32 >= v21 )
            goto LABEL_810;
        }
      }
      if ( (unsigned __int64)v32 >= v21 )
        goto LABEL_809;
      v242 = 0xCF1BBCDCBF9B0000LL;
      v243 = 64 - *(_DWORD *)(a1 + 264);
      v244 = v13 - 7;
      v623 = v13 - 3;
      v608 = v13 - 7;
      v615 = v13 - 1;
      v245 = v13 - 32;
      v246 = v633;
      v601 = v245;
      while ( 1 )
      {
        v248 = v24 + 1;
        v247 = *(_QWORD *)(v24 + 1);
        v249 = v24 + 128;
        v250 = (*(_QWORD *)v24 * v242) >> v243;
        v251 = *(_DWORD *)(v9 + 4 * v250);
        while ( 1 )
        {
          v252 = v31;
          _X0 = v32;
          v254 = (v247 * v242) >> v243;
          v255 = *(_DWORD *)&v31[-(unsigned int)v30];
          v256 = (_DWORD)v24 - v12;
          *(_DWORD *)(v9 + 4 * v250) = (_DWORD)v24 - v12;
          if ( (_DWORD)v30 && *(_DWORD *)v252 == v255 )
          {
            v261 = *(v252 - 1) == v252[-(unsigned int)v30 - 1];
            if ( *(v252 - 1) == v252[-(unsigned int)v30 - 1] )
              v262 = 5;
            else
              v262 = 4;
            v263 = (_DWORD)v248 - v12;
            v248 = &v252[-v261];
            v264 = (unsigned __int8 *)&v252[-(unsigned int)v30 - v261];
            *(_DWORD *)(v9 + 4 * v254) = v263;
            v265 = 1;
            v63 = v30;
            goto LABEL_351;
          }
          if ( v251 >= (unsigned int)v20 && *(_DWORD *)v24 == *(_DWORD *)(v12 + v251) )
          {
            LODWORD(v252) = (_DWORD)v248;
            v250 = (v247 * v242) >> v243;
            v248 = v24;
            v257 = v251;
            goto LABEL_340;
          }
          v257 = *(unsigned int *)(v9 + 4 * v254);
          v250 = (*(_QWORD *)v252 * v242) >> v243;
          v256 = (_DWORD)v248 - v12;
          *(_DWORD *)(v9 + 4 * v254) = (_DWORD)v248 - v12;
          if ( (unsigned int)v257 >= (unsigned int)v20 && *(_DWORD *)v248 == *(_DWORD *)(v12 + v257) )
            break;
          v251 = *(_DWORD *)(v9 + 4 * v250);
          v247 = *(_QWORD *)_X0;
          v31 = &v252[v246];
          if ( &v252[v246] >= v249 )
          {
            v258 = v246 + 1;
            __asm
            {
              PRFM            #0, [X0,#0x40]
              PRFM            #0, [X0,#0x80]
            }
            v249 += 128;
          }
          else
          {
            v258 = v246;
          }
          v32 = &_X0[v246];
          v246 = v258;
          v248 = _X0;
          v24 = v252;
          if ( (unsigned __int64)v32 >= v21 )
            goto LABEL_809;
        }
        v251 = v257;
        v266 = v257;
        if ( v246 < 5 )
        {
LABEL_340:
          *(_DWORD *)(v9 + 4 * v250) = (_DWORD)v252 - v12;
          v266 = v251;
        }
        v264 = (unsigned __int8 *)(v12 + v257);
        v63 = (unsigned int)((_DWORD)v248 - (v12 + v257));
        v265 = v63 + 3;
        if ( v266 <= (unsigned int)v20 || v248 <= v5 )
        {
          v29 = v30;
          v262 = 4;
        }
        else
        {
          v267 = (unsigned __int8 *)(v248 - 1);
          v268 = (unsigned __int8 *)(v12 - 1 + v257);
          v262 = 4;
          while ( *v267 == *v268 )
          {
            ++v262;
            v269 = v267 - 1;
            v270 = v268 - 1;
            if ( v267 > (unsigned __int8 *)v5 )
            {
              --v267;
              v579 = (unsigned __int64)v268-- > v628;
              if ( v579 )
                continue;
            }
            v248 = (char *)(v269 + 1);
            v264 = v270 + 1;
            goto LABEL_350;
          }
          v248 = (char *)(v267 + 1);
          v264 = v268 + 1;
LABEL_350:
          v29 = v30;
        }
LABEL_351:
        v271 = &v248[v262];
        v272 = &v264[v262];
        if ( v244 <= (unsigned __int64)&v248[v262] )
        {
          v275 = &v248[v262];
LABEL_358:
          if ( (unsigned __int64)v275 < v623 && *(_DWORD *)v272 == *(_DWORD *)v275 )
          {
            v272 += 4;
            v275 += 4;
          }
          if ( (unsigned __int64)v275 < v615 && *(unsigned __int16 *)v272 == *(unsigned __int16 *)v275 )
          {
            v272 += 2;
            v275 += 2;
          }
          if ( (unsigned __int64)v275 < v636 && *v272 == (unsigned __int8)*v275 )
            ++v275;
          v280 = v275 - v271;
        }
        else
        {
          v273 = *(_QWORD *)v272;
          if ( v273 == *(_QWORD *)v271 )
          {
            v274 = 0;
            v272 = &v264[v262 + 8];
            v275 = &v248[v262 + 8];
            do
            {
              if ( (unsigned __int64)v275 >= v244 )
                goto LABEL_358;
              v277 = *(_QWORD *)v272;
              v272 += 8;
              v276 = v277;
              v279 = *(_QWORD *)v275;
              v275 += 8;
              v278 = v279;
              v274 += 8;
            }
            while ( v276 == v279 );
            v280 = v274 + (__clz(__rbit64(v278 ^ v276)) >> 3);
          }
          else
          {
            v280 = __clz(__rbit64(*(_QWORD *)v271 ^ v273)) >> 3;
          }
        }
        v281 = v248 - v5;
        v282 = *(_OWORD **)(a2 + 24);
        if ( (unsigned __int64)v248 <= v245 )
        {
          *v282 = *(_OWORD *)v5;
          v286 = *(_QWORD *)(a2 + 24);
          if ( (unsigned __int64)v281 <= 0x10 )
          {
            *(_QWORD *)(a2 + 24) = v286 + v281;
            v285 = *(_QWORD *)(a2 + 8);
            goto LABEL_380;
          }
          *(_OWORD *)(v286 + 16) = *((_OWORD *)v5 + 1);
          if ( v281 >= 33 )
          {
            v287 = v286 + v281;
            v288 = (_OWORD *)(v286 + 32);
            v289 = (__int128 *)(v5 + 48);
            do
            {
              *v288 = *(v289 - 1);
              v290 = *v289;
              v289 += 2;
              v288[1] = v290;
              v288 += 2;
            }
            while ( (unsigned __int64)v288 < v287 );
          }
        }
        else
        {
          v283 = v5;
          v284 = v265;
          v584 = v281;
          v592 = v280;
          sub_1004DD840(v282, v283, v248);
          v281 = v584;
          v280 = v592;
          v265 = v284;
          v242 = 0xCF1BBCDCBF9B0000LL;
          v21 = v634;
          a2 = v635;
        }
        *(_QWORD *)(a2 + 24) += v281;
        v285 = *(_QWORD *)(a2 + 8);
        if ( (unsigned __int64)v281 >= 0x10000 )
        {
          v308 = (unsigned __int64)(v285 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 1;
          *(_DWORD *)(a2 + 76) = v308;
        }
        v245 = v601;
        v244 = v608;
LABEL_380:
        v291 = v280 + v262;
        *(_WORD *)(v285 + 4) = v281;
        *(_DWORD *)v285 = v265;
        v292 = v280 + v262 - 3;
        if ( v292 >= 0x10000 )
        {
          v307 = (unsigned __int64)(v285 - *(_QWORD *)a2) >> 3;
          *(_DWORD *)(a2 + 72) = 2;
          *(_DWORD *)(a2 + 76) = v307;
        }
        *(_WORD *)(v285 + 6) = v292;
        *(_QWORD *)(a2 + 8) = v285 + 8;
        v5 = &v248[v291];
        if ( (unsigned __int64)&v248[v291] <= v21 )
        {
          *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v12 + 2 + v256) * v242) >> v243)) = v256 + 2;
          *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v5 - 2) * v242) >> v243)) = (_DWORD)v5 - 2 - v12;
          if ( (_DWORD)v29 )
          {
            v293 = v63;
            while ( 1 )
            {
              v63 = v29;
              v29 = v293;
              if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
                break;
              v294 = v5 + 4;
              v295 = &v5[-(unsigned int)v63 + 4];
              if ( v244 <= (unsigned __int64)(v5 + 4) )
              {
                v297 = v5 + 4;
LABEL_394:
                if ( (unsigned __int64)v297 < v623 && *(_DWORD *)v295 == *v297 )
                {
                  v295 += 4;
                  ++v297;
                }
                if ( (unsigned __int64)v297 < v615 && *(unsigned __int16 *)v295 == *(unsigned __int16 *)v297 )
                {
                  v295 += 2;
                  v297 = (_DWORD *)((char *)v297 + 2);
                }
                if ( (unsigned __int64)v297 < v636 && *v295 == *(_BYTE *)v297 )
                  v297 = (_DWORD *)((char *)v297 + 1);
                v302 = (char *)v297 - v294;
              }
              else if ( *(_QWORD *)v295 == *(_QWORD *)v294 )
              {
                v296 = 0;
                v297 = v5 + 12;
                v295 = &v5[-(unsigned int)v63 + 12];
                do
                {
                  if ( (unsigned __int64)v297 >= v244 )
                    goto LABEL_394;
                  v299 = *(_QWORD *)v295;
                  v295 += 8;
                  v298 = v299;
                  v301 = *(_QWORD *)v297;
                  v297 += 2;
                  v300 = v301;
                  v296 += 8;
                }
                while ( v298 == v301 );
                v302 = v296 + (__clz(__rbit64(v300 ^ v298)) >> 3);
              }
              else
              {
                v302 = __clz(__rbit64(*(_QWORD *)v294 ^ *(_QWORD *)v295)) >> 3;
              }
              *(_DWORD *)(v9 + 4 * ((*(_QWORD *)v5 * v242) >> v243)) = (_DWORD)v5 - v12;
              v303 = *(_OWORD **)(a2 + 24);
              if ( (unsigned __int64)v5 <= v245 )
              {
                *v303 = *(_OWORD *)v5;
              }
              else
              {
                v304 = v242;
                sub_1004DD840(v303, v5, v5);
                v245 = v601;
                v244 = v608;
                v242 = v304;
                v21 = v634;
                a2 = v635;
              }
              v305 = *(_QWORD *)(a2 + 8);
              *(_WORD *)(v305 + 4) = 0;
              *(_DWORD *)v305 = 1;
              if ( v302 + 1 >= 0x10000 )
              {
                v306 = (unsigned __int64)(v305 - *(_QWORD *)a2) >> 3;
                *(_DWORD *)(a2 + 72) = 2;
                *(_DWORD *)(a2 + 76) = v306;
              }
              v5 += v302 + 4;
              *(_WORD *)(v305 + 6) = v302 + 1;
              *(_QWORD *)(a2 + 8) = v305 + 8;
              v293 = v63;
              v90 = v29;
              if ( (unsigned __int64)v5 > v21 )
                goto LABEL_414;
            }
            v90 = v63;
            v63 = v293;
          }
          else
          {
            v90 = 0;
          }
        }
        else
        {
          v90 = v29;
        }
LABEL_414:
        v246 = v633;
        v31 = &v5[v633];
        v32 = &v5[v633 + 1];
        v24 = v5;
        v30 = v63;
        v29 = v90;
        if ( (unsigned __int64)v32 >= v21 )
          goto LABEL_810;
      }
    }
    if ( (unsigned __int64)v32 >= v21 )
      goto LABEL_809;
    v377 = 0xCF1BBCDCBB000000LL;
    v378 = 64 - *(_DWORD *)(a1 + 264);
    v379 = v13 - 7;
    v625 = v13 - 3;
    v610 = v13 - 7;
    v617 = v13 - 1;
    v380 = v13 - 32;
    v381 = v633;
    v603 = v380;
    while ( 1 )
    {
      v383 = v24 + 1;
      v382 = *(_QWORD *)(v24 + 1);
      v384 = v24 + 128;
      v385 = (*(_QWORD *)v24 * v377) >> v378;
      v386 = *(_DWORD *)(v9 + 4 * v385);
      while ( 1 )
      {
        v387 = v31;
        _X0 = v32;
        v389 = (v382 * v377) >> v378;
        v390 = *(_DWORD *)&v31[-(unsigned int)v30];
        v391 = (_DWORD)v24 - v12;
        *(_DWORD *)(v9 + 4 * v385) = (_DWORD)v24 - v12;
        if ( (_DWORD)v30 && *(_DWORD *)v387 == v390 )
        {
          v396 = *(v387 - 1) == v387[-(unsigned int)v30 - 1];
          if ( *(v387 - 1) == v387[-(unsigned int)v30 - 1] )
            v397 = 5;
          else
            v397 = 4;
          v398 = (_DWORD)v383 - v12;
          v383 = &v387[-v396];
          v399 = (unsigned __int8 *)&v387[-(unsigned int)v30 - v396];
          *(_DWORD *)(v9 + 4 * v389) = v398;
          v400 = 1;
          v63 = v30;
          goto LABEL_547;
        }
        if ( v386 >= (unsigned int)v20 && *(_DWORD *)v24 == *(_DWORD *)(v12 + v386) )
        {
          LODWORD(v387) = (_DWORD)v383;
          v385 = (v382 * v377) >> v378;
          v383 = v24;
          v392 = v386;
          goto LABEL_536;
        }
        v392 = *(unsigned int *)(v9 + 4 * v389);
        v385 = (*(_QWORD *)v387 * v377) >> v378;
        v391 = (_DWORD)v383 - v12;
        *(_DWORD *)(v9 + 4 * v389) = (_DWORD)v383 - v12;
        if ( (unsigned int)v392 >= (unsigned int)v20 && *(_DWORD *)v383 == *(_DWORD *)(v12 + v392) )
          break;
        v386 = *(_DWORD *)(v9 + 4 * v385);
        v382 = *(_QWORD *)_X0;
        v31 = &v387[v381];
        if ( &v387[v381] >= v384 )
        {
          v393 = v381 + 1;
          __asm
          {
            PRFM            #0, [X0,#0x40]
            PRFM            #0, [X0,#0x80]
          }
          v384 += 128;
        }
        else
        {
          v393 = v381;
        }
        v32 = &_X0[v381];
        v381 = v393;
        v383 = _X0;
        v24 = v387;
        if ( (unsigned __int64)v32 >= v21 )
          goto LABEL_809;
      }
      v386 = v392;
      v401 = v392;
      if ( v381 < 5 )
      {
LABEL_536:
        *(_DWORD *)(v9 + 4 * v385) = (_DWORD)v387 - v12;
        v401 = v386;
      }
      v399 = (unsigned __int8 *)(v12 + v392);
      v63 = (unsigned int)((_DWORD)v383 - (v12 + v392));
      v400 = v63 + 3;
      if ( v401 <= (unsigned int)v20 || v383 <= v5 )
      {
        v29 = v30;
        v397 = 4;
      }
      else
      {
        v402 = (unsigned __int8 *)(v383 - 1);
        v403 = (unsigned __int8 *)(v12 - 1 + v392);
        v397 = 4;
        while ( *v402 == *v403 )
        {
          ++v397;
          v404 = v402 - 1;
          v405 = v403 - 1;
          if ( v402 > (unsigned __int8 *)v5 )
          {
            --v402;
            v579 = (unsigned __int64)v403-- > v628;
            if ( v579 )
              continue;
          }
          v383 = (char *)(v404 + 1);
          v399 = v405 + 1;
          goto LABEL_546;
        }
        v383 = (char *)(v402 + 1);
        v399 = v403 + 1;
LABEL_546:
        v29 = v30;
      }
LABEL_547:
      v406 = &v383[v397];
      v407 = &v399[v397];
      if ( v379 <= (unsigned __int64)&v383[v397] )
      {
        v410 = &v383[v397];
LABEL_554:
        if ( (unsigned __int64)v410 < v625 && *(_DWORD *)v407 == *(_DWORD *)v410 )
        {
          v407 += 4;
          v410 += 4;
        }
        if ( (unsigned __int64)v410 < v617 && *(unsigned __int16 *)v407 == *(unsigned __int16 *)v410 )
        {
          v407 += 2;
          v410 += 2;
        }
        if ( (unsigned __int64)v410 < v636 && *v407 == (unsigned __int8)*v410 )
          ++v410;
        v415 = v410 - v406;
      }
      else
      {
        v408 = *(_QWORD *)v407;
        if ( v408 == *(_QWORD *)v406 )
        {
          v409 = 0;
          v407 = &v399[v397 + 8];
          v410 = &v383[v397 + 8];
          do
          {
            if ( (unsigned __int64)v410 >= v379 )
              goto LABEL_554;
            v412 = *(_QWORD *)v407;
            v407 += 8;
            v411 = v412;
            v414 = *(_QWORD *)v410;
            v410 += 8;
            v413 = v414;
            v409 += 8;
          }
          while ( v411 == v414 );
          v415 = v409 + (__clz(__rbit64(v413 ^ v411)) >> 3);
        }
        else
        {
          v415 = __clz(__rbit64(*(_QWORD *)v406 ^ v408)) >> 3;
        }
      }
      v416 = v383 - v5;
      v417 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v383 <= v380 )
      {
        *v417 = *(_OWORD *)v5;
        v421 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v416 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v421 + v416;
          v420 = *(_QWORD *)(a2 + 8);
          goto LABEL_576;
        }
        *(_OWORD *)(v421 + 16) = *((_OWORD *)v5 + 1);
        if ( v416 >= 33 )
        {
          v422 = v421 + v416;
          v423 = (_OWORD *)(v421 + 32);
          v424 = (__int128 *)(v5 + 48);
          do
          {
            *v423 = *(v424 - 1);
            v425 = *v424;
            v424 += 2;
            v423[1] = v425;
            v423 += 2;
          }
          while ( (unsigned __int64)v423 < v422 );
        }
      }
      else
      {
        v418 = v5;
        v419 = v400;
        v586 = v416;
        v594 = v415;
        sub_1004DD840(v417, v418, v383);
        v416 = v586;
        v415 = v594;
        v400 = v419;
        v377 = 0xCF1BBCDCBB000000LL;
        v21 = v634;
        a2 = v635;
      }
      *(_QWORD *)(a2 + 24) += v416;
      v420 = *(_QWORD *)(a2 + 8);
      if ( (unsigned __int64)v416 >= 0x10000 )
      {
        v443 = (unsigned __int64)(v420 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v443;
      }
      v380 = v603;
      v379 = v610;
LABEL_576:
      v426 = v415 + v397;
      *(_WORD *)(v420 + 4) = v416;
      *(_DWORD *)v420 = v400;
      v427 = v415 + v397 - 3;
      if ( v427 >= 0x10000 )
      {
        v442 = (unsigned __int64)(v420 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v442;
      }
      *(_WORD *)(v420 + 6) = v427;
      *(_QWORD *)(a2 + 8) = v420 + 8;
      v5 = &v383[v426];
      if ( (unsigned __int64)&v383[v426] <= v21 )
      {
        *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v12 + 2 + v391) * v377) >> v378)) = v391 + 2;
        *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v5 - 2) * v377) >> v378)) = (_DWORD)v5 - 2 - v12;
        if ( (_DWORD)v29 )
        {
          v428 = v63;
          while ( 1 )
          {
            v63 = v29;
            v29 = v428;
            if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
              break;
            v429 = v5 + 4;
            v430 = &v5[-(unsigned int)v63 + 4];
            if ( v379 <= (unsigned __int64)(v5 + 4) )
            {
              v432 = v5 + 4;
LABEL_590:
              if ( (unsigned __int64)v432 < v625 && *(_DWORD *)v430 == *v432 )
              {
                v430 += 4;
                ++v432;
              }
              if ( (unsigned __int64)v432 < v617 && *(unsigned __int16 *)v430 == *(unsigned __int16 *)v432 )
              {
                v430 += 2;
                v432 = (_DWORD *)((char *)v432 + 2);
              }
              if ( (unsigned __int64)v432 < v636 && *v430 == *(_BYTE *)v432 )
                v432 = (_DWORD *)((char *)v432 + 1);
              v437 = (char *)v432 - v429;
            }
            else if ( *(_QWORD *)v430 == *(_QWORD *)v429 )
            {
              v431 = 0;
              v432 = v5 + 12;
              v430 = &v5[-(unsigned int)v63 + 12];
              do
              {
                if ( (unsigned __int64)v432 >= v379 )
                  goto LABEL_590;
                v434 = *(_QWORD *)v430;
                v430 += 8;
                v433 = v434;
                v436 = *(_QWORD *)v432;
                v432 += 2;
                v435 = v436;
                v431 += 8;
              }
              while ( v433 == v436 );
              v437 = v431 + (__clz(__rbit64(v435 ^ v433)) >> 3);
            }
            else
            {
              v437 = __clz(__rbit64(*(_QWORD *)v429 ^ *(_QWORD *)v430)) >> 3;
            }
            *(_DWORD *)(v9 + 4 * ((*(_QWORD *)v5 * v377) >> v378)) = (_DWORD)v5 - v12;
            v438 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v380 )
            {
              *v438 = *(_OWORD *)v5;
            }
            else
            {
              v439 = v377;
              sub_1004DD840(v438, v5, v5);
              v380 = v603;
              v379 = v610;
              v377 = v439;
              v21 = v634;
              a2 = v635;
            }
            v440 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v440 + 4) = 0;
            *(_DWORD *)v440 = 1;
            if ( v437 + 1 >= 0x10000 )
            {
              v441 = (unsigned __int64)(v440 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v441;
            }
            v5 += v437 + 4;
            *(_WORD *)(v440 + 6) = v437 + 1;
            *(_QWORD *)(a2 + 8) = v440 + 8;
            v428 = v63;
            v90 = v29;
            if ( (unsigned __int64)v5 > v21 )
              goto LABEL_610;
          }
          v90 = v63;
          v63 = v428;
        }
        else
        {
          v90 = 0;
        }
      }
      else
      {
        v90 = v29;
      }
LABEL_610:
      v381 = v633;
      v31 = &v5[v633];
      v32 = &v5[v633 + 1];
      v24 = v5;
      v30 = v63;
      v29 = v90;
      if ( (unsigned __int64)v32 >= v21 )
        goto LABEL_810;
    }
  }
  if ( v7 == 5 )
  {
    if ( (unsigned __int64)v32 >= v21 )
      goto LABEL_809;
    v309 = 0xCF1BBCDCBB000000LL;
    v310 = 64 - *(_DWORD *)(a1 + 264);
    v311 = v13 - 7;
    v624 = v13 - 3;
    v609 = v13 - 7;
    v616 = v13 - 1;
    v312 = v13 - 32;
    v313 = v633;
    v602 = v312;
    while ( 1 )
    {
      v315 = v24 + 1;
      v314 = *(_QWORD *)(v24 + 1);
      v316 = v24 + 128;
      v317 = (*(_QWORD *)v24 * v309) >> v310;
      v318 = *(_DWORD *)(v9 + 4 * v317);
      while ( 1 )
      {
        v319 = v31;
        _X0 = v32;
        v321 = (v314 * v309) >> v310;
        v322 = *(_DWORD *)&v31[-(unsigned int)v30];
        v323 = (_DWORD)v24 - v12;
        *(_DWORD *)(v9 + 4 * v317) = (_DWORD)v24 - v12;
        if ( (_DWORD)v30 && *(_DWORD *)v319 == v322 )
        {
          v330 = *(v319 - 1) == v319[-(unsigned int)v30 - 1];
          if ( *(v319 - 1) == v319[-(unsigned int)v30 - 1] )
            v331 = 5;
          else
            v331 = 4;
          v332 = (_DWORD)v315 - v12;
          v315 = &v319[-v330];
          v333 = (unsigned __int8 *)&v319[-(unsigned int)v30 - v330];
          *(_DWORD *)(v9 + 4 * v321) = v332;
          v334 = 1;
          v63 = v30;
          goto LABEL_451;
        }
        v324 = (_DWORD *)(v12 + v318);
        if ( v318 < (unsigned int)v20 )
          v324 = &unk_100675CDA;
        if ( *(_DWORD *)v24 == *v324 && v318 >= (unsigned int)v20 )
        {
          LODWORD(v319) = (_DWORD)v315;
          v317 = v321;
          v315 = v24;
          v325 = v318;
          goto LABEL_440;
        }
        v325 = *(unsigned int *)(v9 + 4 * v321);
        v317 = (*(_QWORD *)v319 * v309) >> v310;
        v323 = (_DWORD)v315 - v12;
        *(_DWORD *)(v9 + 4 * v321) = (_DWORD)v315 - v12;
        v326 = (_DWORD *)(v12 + v325);
        if ( (unsigned int)v325 < (unsigned int)v20 )
          v326 = &unk_100675CDA;
        if ( *(_DWORD *)v315 == *v326 && (unsigned int)v325 >= (unsigned int)v20 )
          break;
        v318 = *(_DWORD *)(v9 + 4 * v317);
        v314 = *(_QWORD *)v32;
        v31 = &v319[v313];
        if ( &v319[v313] >= v316 )
        {
          v327 = v313 + 1;
          __asm
          {
            PRFM            #0, [X0,#0x40]
            PRFM            #0, [X0,#0x80]
          }
          v316 += 128;
        }
        else
        {
          v327 = v313;
        }
        v32 += v313;
        v313 = v327;
        v315 = _X0;
        v24 = v319;
        if ( (unsigned __int64)v32 >= v21 )
          goto LABEL_809;
      }
      v318 = v325;
      v335 = v325;
      if ( v313 < 5 )
      {
LABEL_440:
        *(_DWORD *)(v9 + 4 * v317) = (_DWORD)v319 - v12;
        v335 = v318;
      }
      v333 = (unsigned __int8 *)(v12 + v325);
      v63 = (unsigned int)((_DWORD)v315 - (v12 + v325));
      v334 = v63 + 3;
      if ( v335 <= (unsigned int)v20 || v315 <= v5 )
      {
        v29 = v30;
        v331 = 4;
      }
      else
      {
        v336 = (unsigned __int8 *)(v315 - 1);
        v337 = (unsigned __int8 *)(v12 - 1 + v325);
        v331 = 4;
        while ( *v336 == *v337 )
        {
          ++v331;
          v338 = v336 - 1;
          v339 = v337 - 1;
          if ( v336 > (unsigned __int8 *)v5 )
          {
            --v336;
            v579 = (unsigned __int64)v337-- > v628;
            if ( v579 )
              continue;
          }
          v315 = (char *)(v338 + 1);
          v333 = v339 + 1;
          goto LABEL_450;
        }
        v315 = (char *)(v336 + 1);
        v333 = v337 + 1;
LABEL_450:
        v29 = v30;
      }
LABEL_451:
      v340 = &v315[v331];
      v341 = &v333[v331];
      if ( v311 <= (unsigned __int64)&v315[v331] )
      {
        v343 = &v315[v331];
LABEL_458:
        if ( (unsigned __int64)v343 < v624 && *(_DWORD *)v341 == *(_DWORD *)v343 )
        {
          v341 += 4;
          v343 += 4;
        }
        if ( (unsigned __int64)v343 < v616 && *(unsigned __int16 *)v341 == *(unsigned __int16 *)v343 )
        {
          v341 += 2;
          v343 += 2;
        }
        if ( (unsigned __int64)v343 < v636 && *v341 == (unsigned __int8)*v343 )
          ++v343;
        v348 = v343 - v340;
      }
      else if ( *(_QWORD *)v341 == *(_QWORD *)v340 )
      {
        v342 = 0;
        v341 = &v333[v331 + 8];
        v343 = &v315[v331 + 8];
        do
        {
          if ( (unsigned __int64)v343 >= v311 )
            goto LABEL_458;
          v345 = *(_QWORD *)v341;
          v341 += 8;
          v344 = v345;
          v347 = *(_QWORD *)v343;
          v343 += 8;
          v346 = v347;
          v342 += 8;
        }
        while ( v344 == v347 );
        v348 = v342 + (__clz(__rbit64(v346 ^ v344)) >> 3);
      }
      else
      {
        v348 = __clz(__rbit64(*(_QWORD *)v340 ^ *(_QWORD *)v341)) >> 3;
      }
      v349 = v315 - v5;
      v350 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v315 <= v312 )
      {
        *v350 = *(_OWORD *)v5;
        v354 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v349 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v354 + v349;
          v353 = *(_QWORD *)(a2 + 8);
          goto LABEL_480;
        }
        *(_OWORD *)(v354 + 16) = *((_OWORD *)v5 + 1);
        if ( v349 >= 33 )
        {
          v355 = v354 + v349;
          v356 = (_OWORD *)(v354 + 32);
          v357 = (__int128 *)(v5 + 48);
          do
          {
            *v356 = *(v357 - 1);
            v358 = *v357;
            v357 += 2;
            v356[1] = v358;
            v356 += 2;
          }
          while ( (unsigned __int64)v356 < v355 );
        }
      }
      else
      {
        v351 = v5;
        v352 = v334;
        v585 = v349;
        v593 = v348;
        sub_1004DD840(v350, v351, v315);
        v349 = v585;
        v348 = v593;
        v334 = v352;
        v309 = 0xCF1BBCDCBB000000LL;
        v21 = v634;
        a2 = v635;
      }
      *(_QWORD *)(a2 + 24) += v349;
      v353 = *(_QWORD *)(a2 + 8);
      if ( (unsigned __int64)v349 >= 0x10000 )
      {
        v376 = (unsigned __int64)(v353 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v376;
      }
      v312 = v602;
      v311 = v609;
LABEL_480:
      v359 = v348 + v331;
      *(_WORD *)(v353 + 4) = v349;
      *(_DWORD *)v353 = v334;
      v360 = v348 + v331 - 3;
      if ( v360 >= 0x10000 )
      {
        v375 = (unsigned __int64)(v353 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v375;
      }
      *(_WORD *)(v353 + 6) = v360;
      *(_QWORD *)(a2 + 8) = v353 + 8;
      v5 = &v315[v359];
      if ( (unsigned __int64)&v315[v359] <= v21 )
      {
        *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v12 + 2 + v323) * v309) >> v310)) = v323 + 2;
        *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v5 - 2) * v309) >> v310)) = (_DWORD)v5 - 2 - v12;
        if ( (_DWORD)v29 )
        {
          v361 = v63;
          while ( 1 )
          {
            v63 = v29;
            v29 = v361;
            if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
              break;
            v362 = v5 + 4;
            v363 = &v5[-(unsigned int)v63 + 4];
            if ( v311 <= (unsigned __int64)(v5 + 4) )
            {
              v365 = v5 + 4;
LABEL_494:
              if ( (unsigned __int64)v365 < v624 && *(_DWORD *)v363 == *v365 )
              {
                v363 += 4;
                ++v365;
              }
              if ( (unsigned __int64)v365 < v616 && *(unsigned __int16 *)v363 == *(unsigned __int16 *)v365 )
              {
                v363 += 2;
                v365 = (_DWORD *)((char *)v365 + 2);
              }
              if ( (unsigned __int64)v365 < v636 && *v363 == *(_BYTE *)v365 )
                v365 = (_DWORD *)((char *)v365 + 1);
              v370 = (char *)v365 - v362;
            }
            else if ( *(_QWORD *)v363 == *(_QWORD *)v362 )
            {
              v364 = 0;
              v365 = v5 + 12;
              v363 = &v5[-(unsigned int)v63 + 12];
              do
              {
                if ( (unsigned __int64)v365 >= v311 )
                  goto LABEL_494;
                v367 = *(_QWORD *)v363;
                v363 += 8;
                v366 = v367;
                v369 = *(_QWORD *)v365;
                v365 += 2;
                v368 = v369;
                v364 += 8;
              }
              while ( v366 == v369 );
              v370 = v364 + (__clz(__rbit64(v368 ^ v366)) >> 3);
            }
            else
            {
              v370 = __clz(__rbit64(*(_QWORD *)v362 ^ *(_QWORD *)v363)) >> 3;
            }
            *(_DWORD *)(v9 + 4 * ((*(_QWORD *)v5 * v309) >> v310)) = (_DWORD)v5 - v12;
            v371 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v312 )
            {
              *v371 = *(_OWORD *)v5;
            }
            else
            {
              v372 = v309;
              sub_1004DD840(v371, v5, v5);
              v312 = v602;
              v311 = v609;
              v309 = v372;
              v21 = v634;
              a2 = v635;
            }
            v373 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v373 + 4) = 0;
            *(_DWORD *)v373 = 1;
            if ( v370 + 1 >= 0x10000 )
            {
              v374 = (unsigned __int64)(v373 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v374;
            }
            v5 += v370 + 4;
            *(_WORD *)(v373 + 6) = v370 + 1;
            *(_QWORD *)(a2 + 8) = v373 + 8;
            v361 = v63;
            v90 = v29;
            if ( (unsigned __int64)v5 > v21 )
              goto LABEL_514;
          }
          v90 = v63;
          v63 = v361;
        }
        else
        {
          v90 = 0;
        }
      }
      else
      {
        v90 = v29;
      }
LABEL_514:
      v313 = v633;
      v31 = &v5[v633];
      v32 = &v5[v633 + 1];
      v24 = v5;
      v30 = v63;
      v29 = v90;
      if ( (unsigned __int64)v32 >= v21 )
        goto LABEL_810;
    }
  }
  if ( v7 == 6 )
  {
    if ( (unsigned __int64)v32 >= v21 )
      goto LABEL_809;
    v174 = 0xCF1BBCDCBF9B0000LL;
    v175 = 64 - *(_DWORD *)(a1 + 264);
    v176 = v13 - 7;
    v622 = v13 - 3;
    v607 = v13 - 7;
    v614 = v13 - 1;
    v177 = v13 - 32;
    v178 = v633;
    v600 = v177;
    while ( 1 )
    {
      v180 = v24 + 1;
      v179 = *(_QWORD *)(v24 + 1);
      v181 = v24 + 128;
      v182 = (*(_QWORD *)v24 * v174) >> v175;
      v183 = *(_DWORD *)(v9 + 4 * v182);
      while ( 1 )
      {
        v184 = v31;
        _X0 = v32;
        v186 = (v179 * v174) >> v175;
        v187 = *(_DWORD *)&v31[-(unsigned int)v30];
        v188 = (_DWORD)v24 - v12;
        *(_DWORD *)(v9 + 4 * v182) = (_DWORD)v24 - v12;
        if ( (_DWORD)v30 && *(_DWORD *)v184 == v187 )
        {
          v195 = *(v184 - 1) == v184[-(unsigned int)v30 - 1];
          if ( *(v184 - 1) == v184[-(unsigned int)v30 - 1] )
            v196 = 5;
          else
            v196 = 4;
          v197 = (_DWORD)v180 - v12;
          v180 = &v184[-v195];
          v198 = (unsigned __int8 *)&v184[-(unsigned int)v30 - v195];
          *(_DWORD *)(v9 + 4 * v186) = v197;
          v199 = 1;
          v63 = v30;
          goto LABEL_255;
        }
        v189 = (_DWORD *)(v12 + v183);
        if ( v183 < (unsigned int)v20 )
          v189 = &unk_100675CDA;
        if ( *(_DWORD *)v24 == *v189 && v183 >= (unsigned int)v20 )
        {
          LODWORD(v184) = (_DWORD)v180;
          v182 = v186;
          v180 = v24;
          v190 = v183;
          goto LABEL_244;
        }
        v190 = *(unsigned int *)(v9 + 4 * v186);
        v182 = (*(_QWORD *)v184 * v174) >> v175;
        v188 = (_DWORD)v180 - v12;
        *(_DWORD *)(v9 + 4 * v186) = (_DWORD)v180 - v12;
        v191 = (_DWORD *)(v12 + v190);
        if ( (unsigned int)v190 < (unsigned int)v20 )
          v191 = &unk_100675CDA;
        if ( *(_DWORD *)v180 == *v191 && (unsigned int)v190 >= (unsigned int)v20 )
          break;
        v183 = *(_DWORD *)(v9 + 4 * v182);
        v179 = *(_QWORD *)v32;
        v31 = &v184[v178];
        if ( &v184[v178] >= v181 )
        {
          v192 = v178 + 1;
          __asm
          {
            PRFM            #0, [X0,#0x40]
            PRFM            #0, [X0,#0x80]
          }
          v181 += 128;
        }
        else
        {
          v192 = v178;
        }
        v32 += v178;
        v178 = v192;
        v180 = _X0;
        v24 = v184;
        if ( (unsigned __int64)v32 >= v21 )
          goto LABEL_809;
      }
      v183 = v190;
      v200 = v190;
      if ( v178 < 5 )
      {
LABEL_244:
        *(_DWORD *)(v9 + 4 * v182) = (_DWORD)v184 - v12;
        v200 = v183;
      }
      v198 = (unsigned __int8 *)(v12 + v190);
      v63 = (unsigned int)((_DWORD)v180 - (v12 + v190));
      v199 = v63 + 3;
      if ( v200 <= (unsigned int)v20 || v180 <= v5 )
      {
        v29 = v30;
        v196 = 4;
      }
      else
      {
        v201 = (unsigned __int8 *)(v180 - 1);
        v202 = (unsigned __int8 *)(v12 - 1 + v190);
        v196 = 4;
        while ( *v201 == *v202 )
        {
          ++v196;
          v203 = v201 - 1;
          v204 = v202 - 1;
          if ( v201 > (unsigned __int8 *)v5 )
          {
            --v201;
            v579 = (unsigned __int64)v202-- > v628;
            if ( v579 )
              continue;
          }
          v180 = (char *)(v203 + 1);
          v198 = v204 + 1;
          goto LABEL_254;
        }
        v180 = (char *)(v201 + 1);
        v198 = v202 + 1;
LABEL_254:
        v29 = v30;
      }
LABEL_255:
      v205 = &v180[v196];
      v206 = &v198[v196];
      if ( v176 <= (unsigned __int64)&v180[v196] )
      {
        v208 = &v180[v196];
LABEL_262:
        if ( (unsigned __int64)v208 < v622 && *(_DWORD *)v206 == *(_DWORD *)v208 )
        {
          v206 += 4;
          v208 += 4;
        }
        if ( (unsigned __int64)v208 < v614 && *(unsigned __int16 *)v206 == *(unsigned __int16 *)v208 )
        {
          v206 += 2;
          v208 += 2;
        }
        if ( (unsigned __int64)v208 < v636 && *v206 == (unsigned __int8)*v208 )
          ++v208;
        v213 = v208 - v205;
      }
      else if ( *(_QWORD *)v206 == *(_QWORD *)v205 )
      {
        v207 = 0;
        v206 = &v198[v196 + 8];
        v208 = &v180[v196 + 8];
        do
        {
          if ( (unsigned __int64)v208 >= v176 )
            goto LABEL_262;
          v210 = *(_QWORD *)v206;
          v206 += 8;
          v209 = v210;
          v212 = *(_QWORD *)v208;
          v208 += 8;
          v211 = v212;
          v207 += 8;
        }
        while ( v209 == v212 );
        v213 = v207 + (__clz(__rbit64(v211 ^ v209)) >> 3);
      }
      else
      {
        v213 = __clz(__rbit64(*(_QWORD *)v205 ^ *(_QWORD *)v206)) >> 3;
      }
      v214 = v180 - v5;
      v215 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v180 <= v177 )
      {
        *v215 = *(_OWORD *)v5;
        v219 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v214 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v219 + v214;
          v218 = *(_QWORD *)(a2 + 8);
          goto LABEL_284;
        }
        *(_OWORD *)(v219 + 16) = *((_OWORD *)v5 + 1);
        if ( v214 >= 33 )
        {
          v220 = v219 + v214;
          v221 = (_OWORD *)(v219 + 32);
          v222 = (__int128 *)(v5 + 48);
          do
          {
            *v221 = *(v222 - 1);
            v223 = *v222;
            v222 += 2;
            v221[1] = v223;
            v221 += 2;
          }
          while ( (unsigned __int64)v221 < v220 );
        }
      }
      else
      {
        v216 = v5;
        v217 = v199;
        v583 = v214;
        v591 = v213;
        sub_1004DD840(v215, v216, v180);
        v214 = v583;
        v213 = v591;
        v199 = v217;
        v174 = 0xCF1BBCDCBF9B0000LL;
        v21 = v634;
        a2 = v635;
      }
      *(_QWORD *)(a2 + 24) += v214;
      v218 = *(_QWORD *)(a2 + 8);
      if ( (unsigned __int64)v214 >= 0x10000 )
      {
        v241 = (unsigned __int64)(v218 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v241;
      }
      v177 = v600;
      v176 = v607;
LABEL_284:
      v224 = v213 + v196;
      *(_WORD *)(v218 + 4) = v214;
      *(_DWORD *)v218 = v199;
      v225 = v213 + v196 - 3;
      if ( v225 >= 0x10000 )
      {
        v240 = (unsigned __int64)(v218 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v240;
      }
      *(_WORD *)(v218 + 6) = v225;
      *(_QWORD *)(a2 + 8) = v218 + 8;
      v5 = &v180[v224];
      if ( (unsigned __int64)&v180[v224] <= v21 )
      {
        *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v12 + 2 + v188) * v174) >> v175)) = v188 + 2;
        *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v5 - 2) * v174) >> v175)) = (_DWORD)v5 - 2 - v12;
        if ( (_DWORD)v29 )
        {
          v226 = v63;
          while ( 1 )
          {
            v63 = v29;
            v29 = v226;
            if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
              break;
            v227 = v5 + 4;
            v228 = &v5[-(unsigned int)v63 + 4];
            if ( v176 <= (unsigned __int64)(v5 + 4) )
            {
              v230 = v5 + 4;
LABEL_298:
              if ( (unsigned __int64)v230 < v622 && *(_DWORD *)v228 == *v230 )
              {
                v228 += 4;
                ++v230;
              }
              if ( (unsigned __int64)v230 < v614 && *(unsigned __int16 *)v228 == *(unsigned __int16 *)v230 )
              {
                v228 += 2;
                v230 = (_DWORD *)((char *)v230 + 2);
              }
              if ( (unsigned __int64)v230 < v636 && *v228 == *(_BYTE *)v230 )
                v230 = (_DWORD *)((char *)v230 + 1);
              v235 = (char *)v230 - v227;
            }
            else if ( *(_QWORD *)v228 == *(_QWORD *)v227 )
            {
              v229 = 0;
              v230 = v5 + 12;
              v228 = &v5[-(unsigned int)v63 + 12];
              do
              {
                if ( (unsigned __int64)v230 >= v176 )
                  goto LABEL_298;
                v232 = *(_QWORD *)v228;
                v228 += 8;
                v231 = v232;
                v234 = *(_QWORD *)v230;
                v230 += 2;
                v233 = v234;
                v229 += 8;
              }
              while ( v231 == v234 );
              v235 = v229 + (__clz(__rbit64(v233 ^ v231)) >> 3);
            }
            else
            {
              v235 = __clz(__rbit64(*(_QWORD *)v227 ^ *(_QWORD *)v228)) >> 3;
            }
            *(_DWORD *)(v9 + 4 * ((*(_QWORD *)v5 * v174) >> v175)) = (_DWORD)v5 - v12;
            v236 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v177 )
            {
              *v236 = *(_OWORD *)v5;
            }
            else
            {
              v237 = v174;
              sub_1004DD840(v236, v5, v5);
              v177 = v600;
              v176 = v607;
              v174 = v237;
              v21 = v634;
              a2 = v635;
            }
            v238 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v238 + 4) = 0;
            *(_DWORD *)v238 = 1;
            if ( v235 + 1 >= 0x10000 )
            {
              v239 = (unsigned __int64)(v238 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v239;
            }
            v5 += v235 + 4;
            *(_WORD *)(v238 + 6) = v235 + 1;
            *(_QWORD *)(a2 + 8) = v238 + 8;
            v226 = v63;
            v90 = v29;
            if ( (unsigned __int64)v5 > v21 )
              goto LABEL_318;
          }
          v90 = v63;
          v63 = v226;
        }
        else
        {
          v90 = 0;
        }
      }
      else
      {
        v90 = v29;
      }
LABEL_318:
      v178 = v633;
      v31 = &v5[v633];
      v32 = &v5[v633 + 1];
      v24 = v5;
      v30 = v63;
      v29 = v90;
      if ( (unsigned __int64)v32 >= v21 )
        goto LABEL_810;
    }
  }
  if ( v7 != 7 )
  {
    if ( (unsigned __int64)v32 >= v21 )
      goto LABEL_809;
    v444 = 32 - *(_DWORD *)(a1 + 264);
    v445 = v13 - 7;
    v618 = v13 - 7;
    v626 = v13 - 1;
    v446 = v13 - 32;
    v447 = v633;
    v597 = v636 - 3;
    while ( 1 )
    {
      v449 = v24 + 1;
      v448 = *(_DWORD *)(v24 + 1);
      v450 = v24 + 128;
      v451 = (unsigned int)(-1640531535 * *(_DWORD *)v24) >> v444;
      v452 = *(_DWORD *)(v9 + 4LL * (unsigned int)v451);
      while ( 1 )
      {
        v453 = v31;
        _X0 = v32;
        v455 = (unsigned int)(-1640531535 * v448) >> v444;
        v456 = *(_DWORD *)&v31[-(unsigned int)v30];
        v457 = (_DWORD)v24 - v12;
        *(_DWORD *)(v9 + 4 * v451) = (_DWORD)v24 - v12;
        v458 = *(_DWORD *)v453;
        if ( (_DWORD)v30 && v458 == v456 )
        {
          v465 = *(v453 - 1) == v453[-(unsigned int)v30 - 1];
          if ( *(v453 - 1) == v453[-(unsigned int)v30 - 1] )
            v466 = 5;
          else
            v466 = 4;
          v467 = (_DWORD)v449 - v12;
          v449 = &v453[-v465];
          v468 = (unsigned __int8 *)&v453[-(unsigned int)v30 - v465];
          *(_DWORD *)(v9 + 4 * v455) = v467;
          v469 = 1;
          v63 = v30;
          goto LABEL_648;
        }
        v459 = (_DWORD *)(v12 + v452);
        if ( v452 < (unsigned int)v20 )
          v459 = &unk_100675CDA;
        if ( *(_DWORD *)v24 == *v459 )
        {
          if ( v452 >= (unsigned int)v20 )
          {
            LODWORD(v453) = (_DWORD)v449;
            v451 = v455;
            v449 = v24;
            v460 = v452;
            goto LABEL_637;
          }
          v458 = *(_DWORD *)v453;
        }
        v460 = *(unsigned int *)(v9 + 4 * v455);
        v451 = (unsigned int)(-1640531535 * v458) >> v444;
        v457 = (_DWORD)v449 - v12;
        *(_DWORD *)(v9 + 4 * v455) = (_DWORD)v449 - v12;
        v461 = (_DWORD *)(v12 + v460);
        if ( (unsigned int)v460 < (unsigned int)v20 )
          v461 = &unk_100675CDA;
        if ( *(_DWORD *)v449 == *v461 && (unsigned int)v460 >= (unsigned int)v20 )
          break;
        v452 = *(_DWORD *)(v9 + 4 * v451);
        v448 = *(_DWORD *)_X0;
        v31 = &v453[v447];
        if ( &v453[v447] >= v450 )
        {
          v462 = v447 + 1;
          __asm
          {
            PRFM            #0, [X0,#0x40]
            PRFM            #0, [X0,#0x80]
          }
          v450 += 128;
        }
        else
        {
          v462 = v447;
        }
        v32 = &_X0[v447];
        v447 = v462;
        v449 = _X0;
        v24 = v453;
        if ( (unsigned __int64)v32 >= v21 )
          goto LABEL_809;
      }
      v452 = v460;
      v470 = v460;
      if ( v447 < 5 )
      {
LABEL_637:
        *(_DWORD *)(v9 + 4 * v451) = (_DWORD)v453 - v12;
        v470 = v452;
      }
      v468 = (unsigned __int8 *)(v12 + v460);
      v63 = (unsigned int)((_DWORD)v449 - (v12 + v460));
      v469 = v63 + 3;
      if ( v470 <= (unsigned int)v20 || v449 <= v5 )
      {
        v29 = v30;
        v466 = 4;
      }
      else
      {
        v471 = (unsigned __int8 *)(v449 - 1);
        v472 = (unsigned __int8 *)(v12 - 1 + v460);
        v466 = 4;
        while ( *v471 == *v472 )
        {
          ++v466;
          v473 = v471 - 1;
          v474 = v472 - 1;
          if ( v471 > (unsigned __int8 *)v5 )
          {
            --v471;
            v579 = (unsigned __int64)v472-- > v628;
            if ( v579 )
              continue;
          }
          v449 = (char *)(v473 + 1);
          v468 = v474 + 1;
          goto LABEL_647;
        }
        v449 = (char *)(v471 + 1);
        v468 = v472 + 1;
LABEL_647:
        v29 = v30;
      }
LABEL_648:
      v475 = &v449[v466];
      v476 = &v468[v466];
      if ( v445 <= (unsigned __int64)&v449[v466] )
      {
        v478 = &v449[v466];
LABEL_655:
        if ( (unsigned __int64)v478 < v597 && *(_DWORD *)v476 == *(_DWORD *)v478 )
        {
          v476 += 4;
          v478 += 4;
        }
        if ( (unsigned __int64)v478 < v626 && *(unsigned __int16 *)v476 == *(unsigned __int16 *)v478 )
        {
          v476 += 2;
          v478 += 2;
        }
        if ( (unsigned __int64)v478 < v636 && *v476 == (unsigned __int8)*v478 )
          ++v478;
        v483 = v478 - v475;
      }
      else if ( *(_QWORD *)v476 == *(_QWORD *)v475 )
      {
        v477 = 0;
        v476 = &v468[v466 + 8];
        v478 = &v449[v466 + 8];
        do
        {
          if ( (unsigned __int64)v478 >= v445 )
            goto LABEL_655;
          v480 = *(_QWORD *)v476;
          v476 += 8;
          v479 = v480;
          v482 = *(_QWORD *)v478;
          v478 += 8;
          v481 = v482;
          v477 += 8;
        }
        while ( v479 == v482 );
        v483 = v477 + (__clz(__rbit64(v481 ^ v479)) >> 3);
      }
      else
      {
        v483 = __clz(__rbit64(*(_QWORD *)v475 ^ *(_QWORD *)v476)) >> 3;
      }
      v484 = v449 - v5;
      v485 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v449 <= v446 )
      {
        *v485 = *(_OWORD *)v5;
        v489 = *(_QWORD *)(a2 + 24);
        if ( (unsigned __int64)v484 <= 0x10 )
        {
          *(_QWORD *)(a2 + 24) = v489 + v484;
          v488 = *(_QWORD *)(a2 + 8);
          goto LABEL_677;
        }
        *(_OWORD *)(v489 + 16) = *((_OWORD *)v5 + 1);
        if ( v484 >= 33 )
        {
          v490 = v489 + v484;
          v491 = (_OWORD *)(v489 + 32);
          v492 = (__int128 *)(v5 + 48);
          do
          {
            *v491 = *(v492 - 1);
            v493 = *v492;
            v492 += 2;
            v491[1] = v493;
            v491 += 2;
          }
          while ( (unsigned __int64)v491 < v490 );
        }
      }
      else
      {
        v486 = v5;
        v487 = v469;
        v587 = v484;
        v595 = v483;
        sub_1004DD840(v485, v486, v449);
        v484 = v587;
        v483 = v595;
        v469 = v487;
        v21 = v634;
        a2 = v635;
      }
      *(_QWORD *)(a2 + 24) += v484;
      v488 = *(_QWORD *)(a2 + 8);
      if ( (unsigned __int64)v484 >= 0x10000 )
      {
        v510 = (unsigned __int64)(v488 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v510;
      }
      v446 = v636 - 32;
      v445 = v618;
LABEL_677:
      v494 = v483 + v466;
      *(_WORD *)(v488 + 4) = v484;
      *(_DWORD *)v488 = v469;
      v495 = v483 + v466 - 3;
      if ( v495 >= 0x10000 )
      {
        v509 = (unsigned __int64)(v488 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v509;
      }
      *(_WORD *)(v488 + 6) = v495;
      *(_QWORD *)(a2 + 8) = v488 + 8;
      v5 = &v449[v494];
      if ( (unsigned __int64)&v449[v494] <= v21 )
      {
        *(_DWORD *)(v9 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v12 + 2 + v457)) >> v444)) = v457 + 2;
        *(_DWORD *)(v9 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)(v5 - 2)) >> v444)) = (_DWORD)v5 - 2 - v12;
        if ( (_DWORD)v29 )
        {
          v496 = v63;
          while ( 1 )
          {
            v63 = v29;
            v29 = v496;
            if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
              break;
            v497 = v5 + 4;
            v498 = &v5[-(unsigned int)v63 + 4];
            if ( v445 <= (unsigned __int64)(v5 + 4) )
            {
              v500 = v5 + 4;
LABEL_691:
              if ( (unsigned __int64)v500 < v597 && *(_DWORD *)v498 == *v500 )
              {
                v498 += 4;
                ++v500;
              }
              if ( (unsigned __int64)v500 < v626 && *(unsigned __int16 *)v498 == *(unsigned __int16 *)v500 )
              {
                v498 += 2;
                v500 = (_DWORD *)((char *)v500 + 2);
              }
              if ( (unsigned __int64)v500 < v636 && *v498 == *(_BYTE *)v500 )
                v500 = (_DWORD *)((char *)v500 + 1);
              v505 = (char *)v500 - v497;
            }
            else if ( *(_QWORD *)v498 == *(_QWORD *)v497 )
            {
              v499 = 0;
              v500 = v5 + 12;
              v498 = &v5[-(unsigned int)v63 + 12];
              do
              {
                if ( (unsigned __int64)v500 >= v445 )
                  goto LABEL_691;
                v502 = *(_QWORD *)v498;
                v498 += 8;
                v501 = v502;
                v504 = *(_QWORD *)v500;
                v500 += 2;
                v503 = v504;
                v499 += 8;
              }
              while ( v501 == v504 );
              v505 = v499 + (__clz(__rbit64(v503 ^ v501)) >> 3);
            }
            else
            {
              v505 = __clz(__rbit64(*(_QWORD *)v497 ^ *(_QWORD *)v498)) >> 3;
            }
            *(_DWORD *)(v9 + 4LL * ((unsigned int)(-1640531535 * *(_DWORD *)v5) >> v444)) = (_DWORD)v5 - v12;
            v506 = *(_OWORD **)(a2 + 24);
            if ( (unsigned __int64)v5 <= v446 )
            {
              *v506 = *(_OWORD *)v5;
            }
            else
            {
              sub_1004DD840(v506, v5, v5);
              v446 = v636 - 32;
              v445 = v618;
              v21 = v634;
              a2 = v635;
            }
            v507 = *(_QWORD *)(a2 + 8);
            *(_WORD *)(v507 + 4) = 0;
            *(_DWORD *)v507 = 1;
            if ( v505 + 1 >= 0x10000 )
            {
              v508 = (unsigned __int64)(v507 - *(_QWORD *)a2) >> 3;
              *(_DWORD *)(a2 + 72) = 2;
              *(_DWORD *)(a2 + 76) = v508;
            }
            v5 += v505 + 4;
            *(_WORD *)(v507 + 6) = v505 + 1;
            *(_QWORD *)(a2 + 8) = v507 + 8;
            v496 = v63;
            v90 = v29;
            if ( (unsigned __int64)v5 > v21 )
              goto LABEL_711;
          }
          v90 = v63;
          v63 = v496;
        }
        else
        {
          v90 = 0;
        }
      }
      else
      {
        v90 = v29;
      }
LABEL_711:
      v447 = v633;
      v31 = &v5[v633];
      v32 = &v5[v633 + 1];
      v24 = v5;
      v30 = v63;
      v29 = v90;
      if ( (unsigned __int64)v32 >= v21 )
        goto LABEL_810;
    }
  }
  if ( (unsigned __int64)v32 >= v21 )
  {
LABEL_809:
    LODWORD(v63) = v30;
    LODWORD(v90) = v29;
    goto LABEL_810;
  }
  v33 = 0xCF1BBCDCBFA56300LL;
  v34 = 64 - *(_DWORD *)(a1 + 264);
  v35 = v13 - 7;
  v620 = v13 - 3;
  v605 = v13 - 7;
  v612 = v13 - 1;
  v36 = v13 - 32;
  v37 = v633;
  v598 = v36;
  do
  {
    v39 = v24 + 1;
    v38 = *(_QWORD *)(v24 + 1);
    v40 = v24 + 128;
    v41 = (*(_QWORD *)v24 * v33) >> v34;
    v42 = *(_DWORD *)(v9 + 4 * v41);
    while ( 1 )
    {
      v43 = v31;
      _X0 = v32;
      v45 = (v38 * v33) >> v34;
      v46 = *(_DWORD *)&v31[-(unsigned int)v30];
      v47 = (_DWORD)v24 - v12;
      *(_DWORD *)(v9 + 4 * v41) = (_DWORD)v24 - v12;
      if ( (_DWORD)v30 && *(_DWORD *)v43 == v46 )
      {
        v58 = *(v43 - 1) == v43[-(unsigned int)v30 - 1];
        if ( *(v43 - 1) == v43[-(unsigned int)v30 - 1] )
          v59 = 5;
        else
          v59 = 4;
        v60 = (_DWORD)v39 - v12;
        v39 = &v43[-v58];
        v61 = (unsigned __int8 *)&v43[-(unsigned int)v30 - v58];
        *(_DWORD *)(v9 + 4 * v45) = v60;
        v62 = 1;
        v63 = v30;
        goto LABEL_56;
      }
      v48 = (_DWORD *)(v12 + v42);
      if ( v42 < (unsigned int)v20 )
        v48 = &unk_100675CDA;
      if ( *(_DWORD *)v24 == *v48 && v42 >= (unsigned int)v20 )
      {
        LODWORD(v43) = (_DWORD)v39;
        v41 = v45;
        v39 = v24;
        v49 = v42;
        goto LABEL_45;
      }
      v49 = *(unsigned int *)(v9 + 4 * v45);
      v41 = (*(_QWORD *)v43 * v33) >> v34;
      v47 = (_DWORD)v39 - v12;
      *(_DWORD *)(v9 + 4 * v45) = (_DWORD)v39 - v12;
      v50 = (_DWORD *)(v12 + v49);
      if ( (unsigned int)v49 < (unsigned int)v20 )
        v50 = &unk_100675CDA;
      if ( *(_DWORD *)v39 == *v50 && (unsigned int)v49 >= (unsigned int)v20 )
        break;
      v42 = *(_DWORD *)(v9 + 4 * v41);
      v38 = *(_QWORD *)v32;
      v31 = &v43[v37];
      if ( &v43[v37] >= v40 )
      {
        v51 = v37 + 1;
        __asm
        {
          PRFM            #0, [X0,#0x40]
          PRFM            #0, [X0,#0x80]
        }
        v40 += 128;
      }
      else
      {
        v51 = v37;
      }
      v32 += v37;
      v37 = v51;
      v39 = _X0;
      v24 = v43;
      if ( (unsigned __int64)v32 >= v21 )
        goto LABEL_809;
    }
    v42 = v49;
    v64 = v49;
    if ( v37 >= 5 )
      goto LABEL_46;
LABEL_45:
    *(_DWORD *)(v9 + 4 * v41) = (_DWORD)v43 - v12;
    v64 = v42;
LABEL_46:
    v61 = (unsigned __int8 *)(v12 + v49);
    v63 = (unsigned int)((_DWORD)v39 - (v12 + v49));
    v62 = v63 + 3;
    if ( v64 <= (unsigned int)v20 || v39 <= v5 )
    {
      v29 = v30;
      v59 = 4;
    }
    else
    {
      v65 = (unsigned __int8 *)(v39 - 1);
      v66 = (unsigned __int8 *)(v12 - 1 + v49);
      v59 = 4;
      while ( *v65 == *v66 )
      {
        ++v59;
        v67 = v65 - 1;
        v68 = v66 - 1;
        if ( v65 > (unsigned __int8 *)v5 )
        {
          --v65;
          v579 = (unsigned __int64)v66-- > v628;
          if ( v579 )
            continue;
        }
        v39 = (char *)(v67 + 1);
        v61 = v68 + 1;
        goto LABEL_55;
      }
      v39 = (char *)(v65 + 1);
      v61 = v66 + 1;
LABEL_55:
      v29 = v30;
    }
LABEL_56:
    v69 = &v39[v59];
    v70 = &v61[v59];
    if ( v35 <= (unsigned __int64)&v39[v59] )
    {
      v72 = &v39[v59];
    }
    else
    {
      if ( *(_QWORD *)v70 != *(_QWORD *)v69 )
      {
        v77 = __clz(__rbit64(*(_QWORD *)v69 ^ *(_QWORD *)v70)) >> 3;
        goto LABEL_74;
      }
      v71 = 0;
      v70 = &v61[v59 + 8];
      v72 = &v39[v59 + 8];
      while ( (unsigned __int64)v72 < v35 )
      {
        v74 = *(_QWORD *)v70;
        v70 += 8;
        v73 = v74;
        v76 = *(_QWORD *)v72;
        v72 += 8;
        v75 = v76;
        v71 += 8;
        if ( v73 != v76 )
        {
          v77 = v71 + (__clz(__rbit64(v75 ^ v73)) >> 3);
          goto LABEL_74;
        }
      }
    }
    if ( (unsigned __int64)v72 < v620 && *(_DWORD *)v70 == *(_DWORD *)v72 )
    {
      v70 += 4;
      v72 += 4;
    }
    if ( (unsigned __int64)v72 < v612 && *(unsigned __int16 *)v70 == *(unsigned __int16 *)v72 )
    {
      v70 += 2;
      v72 += 2;
    }
    if ( (unsigned __int64)v72 < v636 && *v70 == (unsigned __int8)*v72 )
      ++v72;
    v77 = v72 - v69;
LABEL_74:
    v78 = v39 - v5;
    v79 = *(_OWORD **)(a2 + 24);
    if ( (unsigned __int64)v39 > v36 )
    {
      v80 = v5;
      v81 = v62;
      v581 = v78;
      v589 = v77;
      sub_1004DD840(v79, v80, v39);
      v78 = v581;
      v77 = v589;
      v62 = v81;
      v33 = 0xCF1BBCDCBFA56300LL;
      v21 = v634;
      a2 = v635;
LABEL_76:
      *(_QWORD *)(a2 + 24) += v78;
      v82 = *(_QWORD *)(a2 + 8);
      if ( (unsigned __int64)v78 >= 0x10000 )
      {
        v106 = (unsigned __int64)(v82 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 1;
        *(_DWORD *)(a2 + 76) = v106;
      }
      v36 = v598;
      v35 = v605;
      goto LABEL_85;
    }
    *v79 = *(_OWORD *)v5;
    v83 = *(_QWORD *)(a2 + 24);
    if ( (unsigned __int64)v78 > 0x10 )
    {
      *(_OWORD *)(v83 + 16) = *((_OWORD *)v5 + 1);
      if ( v78 >= 33 )
      {
        v84 = v83 + v78;
        v85 = (_OWORD *)(v83 + 32);
        v86 = (__int128 *)(v5 + 48);
        do
        {
          *v85 = *(v86 - 1);
          v87 = *v86;
          v86 += 2;
          v85[1] = v87;
          v85 += 2;
        }
        while ( (unsigned __int64)v85 < v84 );
      }
      goto LABEL_76;
    }
    *(_QWORD *)(a2 + 24) = v83 + v78;
    v82 = *(_QWORD *)(a2 + 8);
LABEL_85:
    v88 = v77 + v59;
    *(_WORD *)(v82 + 4) = v78;
    *(_DWORD *)v82 = v62;
    v89 = v77 + v59 - 3;
    if ( v89 >= 0x10000 )
    {
      v105 = (unsigned __int64)(v82 - *(_QWORD *)a2) >> 3;
      *(_DWORD *)(a2 + 72) = 2;
      *(_DWORD *)(a2 + 76) = v105;
    }
    *(_WORD *)(v82 + 6) = v89;
    *(_QWORD *)(a2 + 8) = v82 + 8;
    v5 = &v39[v88];
    if ( (unsigned __int64)&v39[v88] > v21 )
    {
      v90 = v29;
      goto LABEL_119;
    }
    *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v12 + 2 + v47) * v33) >> v34)) = v47 + 2;
    *(_DWORD *)(v9 + 4 * ((*(_QWORD *)(v5 - 2) * v33) >> v34)) = (_DWORD)v5 - 2 - v12;
    if ( !(_DWORD)v29 )
    {
      v90 = 0;
      goto LABEL_119;
    }
    v91 = v63;
    while ( 1 )
    {
      v63 = v29;
      v29 = v91;
      if ( *(_DWORD *)v5 != *(_DWORD *)&v5[-(unsigned int)v63] )
        break;
      v92 = v5 + 4;
      v93 = &v5[-(unsigned int)v63 + 4];
      if ( v35 <= (unsigned __int64)(v5 + 4) )
      {
        v95 = v5 + 4;
LABEL_99:
        if ( (unsigned __int64)v95 < v620 && *(_DWORD *)v93 == *v95 )
        {
          v93 += 4;
          ++v95;
        }
        if ( (unsigned __int64)v95 < v612 && *(unsigned __int16 *)v93 == *(unsigned __int16 *)v95 )
        {
          v93 += 2;
          v95 = (_DWORD *)((char *)v95 + 2);
        }
        if ( (unsigned __int64)v95 < v636 && *v93 == *(_BYTE *)v95 )
          v95 = (_DWORD *)((char *)v95 + 1);
        v100 = (char *)v95 - v92;
        goto LABEL_110;
      }
      if ( *(_QWORD *)v93 == *(_QWORD *)v92 )
      {
        v94 = 0;
        v95 = v5 + 12;
        v93 = &v5[-(unsigned int)v63 + 12];
        while ( (unsigned __int64)v95 < v35 )
        {
          v97 = *(_QWORD *)v93;
          v93 += 8;
          v96 = v97;
          v99 = *(_QWORD *)v95;
          v95 += 2;
          v98 = v99;
          v94 += 8;
          if ( v96 != v99 )
          {
            v100 = v94 + (__clz(__rbit64(v98 ^ v96)) >> 3);
            goto LABEL_110;
          }
        }
        goto LABEL_99;
      }
      v100 = __clz(__rbit64(*(_QWORD *)v92 ^ *(_QWORD *)v93)) >> 3;
LABEL_110:
      *(_DWORD *)(v9 + 4 * ((*(_QWORD *)v5 * v33) >> v34)) = (_DWORD)v5 - v12;
      v101 = *(_OWORD **)(a2 + 24);
      if ( (unsigned __int64)v5 <= v36 )
      {
        *v101 = *(_OWORD *)v5;
      }
      else
      {
        v102 = v33;
        sub_1004DD840(v101, v5, v5);
        v36 = v598;
        v35 = v605;
        v33 = v102;
        v21 = v634;
        a2 = v635;
      }
      v103 = *(_QWORD *)(a2 + 8);
      *(_WORD *)(v103 + 4) = 0;
      *(_DWORD *)v103 = 1;
      if ( v100 + 1 >= 0x10000 )
      {
        v104 = (unsigned __int64)(v103 - *(_QWORD *)a2) >> 3;
        *(_DWORD *)(a2 + 72) = 2;
        *(_DWORD *)(a2 + 76) = v104;
      }
      v5 += v100 + 4;
      *(_WORD *)(v103 + 6) = v100 + 1;
      *(_QWORD *)(a2 + 8) = v103 + 8;
      v91 = v63;
      v90 = v29;
      if ( (unsigned __int64)v5 > v21 )
        goto LABEL_119;
    }
    v90 = v63;
    v63 = v91;
LABEL_119:
    v37 = v633;
    v31 = &v5[v633];
    v32 = &v5[v633 + 1];
    v24 = v5;
    v30 = v63;
    v29 = v90;
  }
  while ( (unsigned __int64)v32 < v21 );
LABEL_810:
  v577 = v630;
  if ( v631 <= v629 )
    v578 = 0;
  else
    v578 = v631;
  if ( v630 <= v629 )
    v577 = 0;
  if ( (_DWORD)v63 )
  {
    v578 = v63;
    v579 = v631 > v629;
  }
  else
  {
    v579 = 0;
  }
  if ( v579 )
    v577 = v631;
  if ( (_DWORD)v90 )
    v577 = v90;
  *a3 = v578;
  a3[1] = v577;
  return v636 - (_QWORD)v5;
}
