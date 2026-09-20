// _blake3_compress_xof_portable @ 0x10024a824
__int64 __fastcall blake3_compress_xof_portable(_DWORD *a1, int *a2, int a3, unsigned __int64 a4, int a5, __int64 a6)
{
  int v6; // w10
  int v7; // w11
  int v8; // w8
  unsigned __int64 v9; // t2
  int v10; // w16
  int v11; // w6
  int v12; // w7
  int v13; // w14
  int v14; // w17
  unsigned __int64 v15; // x8
  int v16; // w3
  int v17; // w9
  int v18; // w10
  int v19; // w11
  int v20; // w22
  int v21; // w23
  int v22; // w20
  int v23; // w9
  int v24; // w10
  int v25; // w15
  int v26; // w19
  int v27; // w2
  int v28; // w21
  int v29; // w15
  int v30; // w12
  int v31; // w24
  int v32; // w21
  int v33; // w26
  int v34; // w11
  int v35; // w28
  int v36; // w30
  int v37; // w27
  int v38; // w10
  int v39; // w7
  int v40; // w11
  int v41; // w19
  int v42; // w16
  int v43; // w25
  int v44; // w9
  int v45; // w28
  int v46; // w15
  int v47; // w21
  int v48; // w10
  int v49; // w14
  int v50; // w9
  int v51; // w26
  int v52; // w30
  int v53; // w13
  int v54; // w22
  int v55; // w4
  int v56; // w17
  int v57; // w9
  int v58; // w12
  int v59; // w23
  int v60; // w10
  int v61; // w11
  int v62; // w19
  int v63; // w9
  int v64; // w24
  int v65; // w20
  int v66; // w12
  int v67; // w9
  int v68; // w23
  int v69; // w24
  unsigned __int64 v70; // t2
  int v71; // w27
  int v72; // w10
  int v73; // w20
  int v74; // w12
  int v75; // w11
  int v76; // w27
  int v77; // w10
  int v78; // w13
  int v79; // w27
  int v80; // w12
  int v81; // w10
  int v82; // w25
  int v83; // w23
  int v84; // w20
  int v85; // w30
  int v86; // w25
  int v87; // w28
  int v88; // w23
  int v89; // w10
  int v90; // w19
  int v91; // w20
  int v92; // w24
  int v93; // w26
  int v94; // w10
  int v95; // w9
  int v96; // w15
  int v97; // w19
  int v98; // w22
  int v99; // w21
  int v100; // w9
  int v101; // w11
  unsigned __int64 v102; // t2
  int v103; // w15
  int v104; // w15
  int v105; // w20
  int v106; // w19
  int v107; // w24
  int v108; // w30
  int v109; // w15
  int v110; // w26
  int v111; // w11
  int v112; // w19
  int v113; // w15
  int v114; // w22
  int v115; // w25
  int v116; // w20
  int v117; // w27
  int v118; // w30
  int v119; // w24
  int v120; // w25
  int v121; // w10
  int v122; // w13
  int v123; // w12
  int v124; // w20
  int v125; // w28
  int v126; // w9
  int v127; // w21
  int v128; // w10
  int v129; // w14
  int v130; // w13
  int v131; // w22
  unsigned __int64 v132; // t2
  int v133; // w9
  int v134; // w9
  int v135; // w12
  int v136; // w10
  int v137; // w11
  int v138; // w23
  int v139; // w21
  int v140; // w20
  int v141; // w9
  int v142; // w24
  int v143; // w21
  int v144; // w10
  int v145; // w11
  int v146; // w12
  int v147; // w13
  int v148; // w10
  int v149; // w26
  int v150; // w12
  int v151; // w11
  int v152; // w22
  int v153; // w15
  int v154; // w27
  int v155; // w11
  int v156; // w14
  int v157; // w19
  int v158; // w23
  int v159; // w25
  int v160; // w14
  unsigned __int64 v161; // t2
  int v162; // w22
  int v163; // w15
  int v164; // w28
  int v165; // w13
  int v166; // w9
  int v167; // w30
  int v168; // w14
  int v169; // w15
  int v170; // w27
  int v171; // w19
  int v172; // w9
  int v173; // w22
  int v174; // w10
  int v175; // w13
  int v176; // w14
  int v177; // w15
  int v178; // w28
  int v179; // w30
  int v180; // w10
  int v181; // w24
  int v182; // w11
  int v183; // w14
  int v184; // w15
  int v185; // w20
  int v186; // w13
  int v187; // w26
  int v188; // w11
  int v189; // w21
  int v190; // w12
  int v191; // w14
  int v192; // w11
  int v193; // w15
  unsigned __int64 v194; // t2
  int v195; // w21
  int v196; // w20
  int v197; // w12
  int v198; // w14
  int v199; // w19
  int v200; // w13
  int v201; // w21
  int v202; // w23
  int v203; // w20
  int v204; // w10
  int v205; // w25
  int v206; // w21
  int v207; // w14
  int v208; // w19
  int v209; // w23
  int v210; // w12
  int v211; // w14
  int v212; // w11
  int v213; // w30
  int v214; // w23
  int v215; // w12
  int v216; // w19
  int v217; // w15
  int v218; // w22
  int v219; // w12
  int v220; // w19
  int v221; // w27
  int v222; // w24
  int v223; // w13
  int v224; // w26
  int v225; // w9
  unsigned __int64 v226; // t2
  int v227; // w15
  int v228; // w15
  int v229; // w24
  int v230; // w14
  int v231; // w10
  int v232; // w12
  int v233; // w22
  int v234; // w15
  int v235; // w27
  int v236; // w10
  int v237; // w22
  int v238; // w11
  int v239; // w13
  int v240; // w14
  int v241; // w15
  int v242; // w28
  int v243; // w25
  int v244; // w11
  int v245; // w24
  int v246; // w12
  int v247; // w14
  int v248; // w15
  int v249; // w20
  int v250; // w13
  int v251; // w19
  int v252; // w12
  int v253; // w21
  int v254; // w23
  int v255; // w14
  int v256; // w9
  int v257; // w12
  int v258; // w15
  unsigned __int64 v259; // t2
  int v260; // w21
  int v261; // w20
  int v262; // w23
  int v263; // w14
  int v264; // w13
  int v265; // w21
  int v266; // w26
  int v267; // w20
  int v268; // w11
  int v269; // w30
  int v270; // w21
  int v271; // w14
  int v272; // w12
  int v273; // w23
  int v274; // w27
  int v275; // w25
  int v276; // w26
  int v277; // w23
  int v278; // w12
  int v279; // w14
  int v280; // w15
  int v281; // w22
  int v282; // w19
  int v283; // w10
  int v284; // w12
  int v285; // w13
  int v286; // w9
  int v287; // w10
  unsigned __int64 v288; // t2
  int v289; // w14
  int v290; // w14
  int v291; // w12
  int v292; // w15
  int v293; // w11
  int v294; // w27
  int v295; // w10
  int v296; // w14
  int v297; // w24
  int v298; // w11
  int v299; // w10
  int v300; // w22
  int v301; // w14
  int v302; // w13
  int v303; // w15
  int v304; // w12
  int v305; // w28
  int v306; // w27
  int v307; // w14
  int v308; // w25
  int v309; // w12
  int v310; // w15
  int v311; // w19
  int v312; // w20
  int v313; // w13
  int v314; // w21
  int v315; // w9
  int v316; // w12
  int v317; // w23
  int v318; // w15
  int v319; // w9
  int v320; // w12
  unsigned __int64 v321; // t2
  int v322; // w19
  int v323; // w19
  int v324; // w30
  int v325; // w15
  int v326; // w11
  int v327; // w13
  int v328; // w14
  int v329; // w19
  int v330; // w20
  int v331; // w11
  int v332; // w26
  int v333; // w23
  int v334; // w14
  int v335; // w15
  int v336; // w9
  int v337; // w19
  int v338; // w14
  int v339; // w30
  int v340; // w27
  int v341; // w24
  int v342; // w9
  int v343; // w15
  int v344; // w12
  int v345; // w21
  int v346; // w22
  int v347; // w19
  int v348; // w10
  int v349; // w15
  int v350; // w13
  int v351; // w9
  int v352; // w10
  unsigned __int64 v353; // t2
  int v354; // w12
  int v355; // w12
  int v356; // w15
  int v357; // w14
  int v358; // w11
  int v359; // w22
  int v360; // w10
  int v361; // w12
  int v362; // w25
  int v363; // w11
  int v364; // w10
  int v365; // w21
  int v366; // w12
  int v367; // w13
  int v368; // w14
  int v369; // w15
  int v370; // w26
  int v371; // w28
  int v372; // w12
  int v373; // w22
  int v374; // w14
  int v375; // w15
  int v376; // w19
  int v377; // w20
  int v378; // w13
  int v379; // w27
  int v380; // w9
  int v381; // w14
  int v382; // w23
  int v383; // w15
  int v384; // w19
  int v385; // w14
  unsigned __int64 v386; // t2
  int v387; // w9
  int v388; // w9
  int v389; // w24
  int v390; // w15
  int v391; // w11
  int v392; // w13
  int v393; // w12
  int v394; // w20
  int v395; // w7
  int v396; // w9
  int v397; // w23
  int v398; // w20
  int v399; // w11
  int v400; // w12
  int v401; // w15
  int v402; // w1
  int v403; // w25
  int v404; // w26
  int v405; // w19
  int v406; // w24
  int v407; // w3
  int v408; // w11
  int v409; // w12
  int v410; // w14
  int v411; // w15
  int v412; // w11
  int v413; // w10
  int v414; // w1
  int v415; // w2
  int v416; // w12
  int v417; // w1
  int v418; // w21
  int v419; // w10
  int v420; // w14
  int v421; // w22
  int v422; // w12
  int v423; // w15
  int v424; // w9
  int v425; // w10
  int v426; // w13
  int v427; // w1
  int v428; // w4
  int v429; // w12
  int v430; // w13
  int v431; // w14
  int v432; // w9
  int v433; // w10
  int v434; // w6
  int v435; // w16
  unsigned int v436; // w19
  int v437; // w10
  int v438; // w15
  int v439; // w6
  int v440; // w9
  int v441; // w11
  int v442; // w7
  int v443; // w17
  unsigned int v444; // w20
  int v445; // w9
  int v446; // w14
  int v447; // w2
  int v448; // w11
  int v449; // w2
  int v450; // w3
  unsigned int v452; // w6
  int v453; // w9
  int v454; // w14
  int v455; // w11
  int v456; // w3
  int v457; // w2
  int v458; // [xsp+10h] [xbp-A0h]
  int v459; // [xsp+14h] [xbp-9Ch]
  int v460; // [xsp+18h] [xbp-98h]
  int v461; // [xsp+1Ch] [xbp-94h]
  int v462; // [xsp+20h] [xbp-90h]
  int v463; // [xsp+24h] [xbp-8Ch]
  int v464; // [xsp+28h] [xbp-88h]
  int v465; // [xsp+2Ch] [xbp-84h]
  int v466; // [xsp+30h] [xbp-80h]
  int v467; // [xsp+34h] [xbp-7Ch]
  unsigned int v468; // [xsp+38h] [xbp-78h]
  int v469; // [xsp+3Ch] [xbp-74h]
  int v470; // [xsp+40h] [xbp-70h]
  int v471; // [xsp+44h] [xbp-6Ch]
  int v472; // [xsp+48h] [xbp-68h]
  int v473; // [xsp+4Ch] [xbp-64h]

  v467 = *a2;
  v469 = a2[1];
  v6 = a1[4];
  v7 = a1[5];
  v8 = *a1 + *a2 + v6;
  HIDWORD(v9) = v8 ^ a4;
  LODWORD(v9) = v8 ^ a4;
  v10 = (v9 >> 16) + 1779033703;
  v11 = v10 ^ v6;
  HIDWORD(v9) = v10 ^ v6;
  LODWORD(v9) = v10 ^ v6;
  v12 = v8 + v469 + (v9 >> 12);
  LODWORD(v9) = v12 ^ __ROR4__(v8 ^ a4, 16);
  v13 = v9;
  HIDWORD(v9) = v9;
  v14 = v9 >> 8;
  v15 = HIDWORD(a4);
  v16 = a2[2];
  v471 = a2[3];
  v17 = a1[1] + v16 + v7;
  LODWORD(v15) = v17 ^ v15;
  HIDWORD(v9) = v15;
  LODWORD(v9) = v15;
  v18 = (v9 >> 16) - 1150833019;
  v19 = v18 ^ v7;
  HIDWORD(v9) = v19;
  LODWORD(v9) = v19;
  v20 = v17 + v471 + (v9 >> 12);
  LODWORD(v9) = v20 ^ __ROR4__(v15, 16);
  v21 = v9;
  HIDWORD(v9) = v9;
  v22 = (v9 >> 8) + v18;
  LODWORD(v9) = v22 ^ __ROR4__(v19, 12);
  v23 = v9;
  HIDWORD(v9) = v9;
  v24 = v9 >> 7;
  v472 = a2[4];
  v470 = a2[5];
  v25 = a1[6];
  v26 = a1[7];
  LODWORD(v15) = a1[2] + v472 + v25;
  v27 = v15 ^ a3;
  HIDWORD(v9) = v27;
  LODWORD(v9) = v27;
  v28 = (v9 >> 16) + 1013904242;
  v29 = v28 ^ v25;
  HIDWORD(v9) = v29;
  LODWORD(v9) = v29;
  v30 = v15 + v470 + (v9 >> 12);
  LODWORD(v9) = v30 ^ __ROR4__(v27, 16);
  v31 = v9;
  HIDWORD(v9) = v9;
  v32 = (v9 >> 8) + v28;
  v33 = v32 ^ __ROR4__(v29, 12);
  v473 = a2[7];
  v466 = a2[6];
  v34 = a1[3] + v466 + v26;
  HIDWORD(v9) = v34 ^ a5;
  LODWORD(v9) = v34 ^ a5;
  v35 = (v9 >> 16) - 1521486534;
  v36 = v35 ^ v26;
  HIDWORD(v9) = v35 ^ v26;
  LODWORD(v9) = v35 ^ v26;
  v37 = v34 + v473 + (v9 >> 12);
  v462 = a2[8];
  v463 = a2[9];
  v38 = v12 + v462 + v24;
  LODWORD(v9) = v37 ^ __ROR4__(v34 ^ a5, 16);
  HIDWORD(v9) = v9;
  v39 = v9 >> 8;
  v41 = v14 + v10;
  LODWORD(v9) = v38 ^ __ROR4__(v9, 8);
  v40 = v9;
  HIDWORD(v9) = v9;
  v42 = (v9 >> 16) + v32;
  LODWORD(v9) = __ROR4__(v23, 7);
  v44 = v39 + v35;
  LODWORD(v9) = v42 ^ v9;
  v43 = v9;
  HIDWORD(v9) = v9;
  v45 = v38 + v463 + (v9 >> 12);
  LODWORD(v9) = v45 ^ __ROR4__(v40, 16);
  v46 = v9;
  HIDWORD(v9) = v9;
  v47 = (v9 >> 8) + v42;
  v459 = a2[11];
  v460 = a2[10];
  HIDWORD(v9) = v33;
  LODWORD(v9) = v33;
  v48 = v20 + v460 + (v9 >> 7);
  LODWORD(v9) = v48 ^ __ROR4__(v13, 8);
  v49 = v9;
  HIDWORD(v9) = v9;
  LODWORD(v15) = v44 ^ __ROR4__(v36, 12);
  v50 = (v9 >> 16) + v44;
  LODWORD(v9) = v50 ^ __ROR4__(v33, 7);
  v51 = v9;
  HIDWORD(v9) = v9;
  v52 = v48 + v459 + (v9 >> 12);
  LODWORD(v9) = v52 ^ __ROR4__(v49, 16);
  v53 = v9;
  HIDWORD(v9) = v9;
  v54 = (v9 >> 8) + v50;
  v55 = a2[12];
  v56 = a2[13];
  HIDWORD(v9) = v15;
  LODWORD(v9) = v15;
  v57 = v30 + v55 + (v9 >> 7);
  v58 = v41 ^ __ROR4__(v11, 12);
  LODWORD(v9) = v57 ^ __ROR4__(v21, 8);
  v59 = v9;
  HIDWORD(v9) = v9;
  v60 = (v9 >> 16) + v41;
  LODWORD(v9) = v60 ^ __ROR4__(v15, 7);
  v61 = v9;
  HIDWORD(v9) = v9;
  v62 = v57 + v56 + (v9 >> 12);
  v464 = a2[14];
  HIDWORD(v9) = v58;
  LODWORD(v9) = v58;
  v63 = v37 + v464 + (v9 >> 7);
  LODWORD(v9) = v63 ^ __ROR4__(v31, 8);
  v64 = v9;
  HIDWORD(v9) = v9;
  v65 = (v9 >> 16) + v22;
  v458 = a2[15];
  LODWORD(v9) = v65 ^ __ROR4__(v58, 7);
  v66 = v9;
  HIDWORD(v9) = v9;
  v67 = v63 + v458 + (v9 >> 12);
  LODWORD(v9) = __ROR4__(v59, 16);
  v68 = v62 ^ v9;
  v70 = __PAIR64__(v62 ^ (unsigned int)v9, __ROR4__(v64, 16));
  v69 = v67 ^ v70;
  LODWORD(v70) = v68;
  v71 = v70 >> 8;
  HIDWORD(v70) = v69;
  LODWORD(v70) = v69;
  v72 = v71 + v60;
  v73 = (v70 >> 8) + v65;
  v461 = v16;
  LODWORD(v70) = v73 ^ __ROR4__(v66, 12);
  LODWORD(v15) = v70;
  HIDWORD(v70) = v70;
  v74 = v45 + v16 + (v70 >> 7);
  v75 = v72 ^ __ROR4__(v61, 12);
  LODWORD(v70) = v74 ^ __ROR4__(v53, 8);
  v76 = v70;
  HIDWORD(v70) = v70;
  v77 = (v70 >> 16) + v72;
  LODWORD(v70) = v77 ^ __ROR4__(v15, 7);
  v78 = v70;
  HIDWORD(v70) = v70;
  LODWORD(v15) = v74 + v466 + (v70 >> 12);
  LODWORD(v70) = v15 ^ __ROR4__(v76, 16);
  v79 = v70;
  HIDWORD(v70) = v70;
  v80 = (v70 >> 8) + v77;
  LODWORD(v70) = v47 ^ __ROR4__(v43, 12);
  v81 = v70;
  HIDWORD(v70) = v70;
  v82 = v52 + v471 + (v70 >> 7);
  LODWORD(v70) = v82 ^ __ROR4__(v68, 8);
  v83 = v70;
  HIDWORD(v70) = v70;
  v84 = (v70 >> 16) + v73;
  LODWORD(v70) = v84 ^ __ROR4__(v81, 7);
  v85 = v70;
  HIDWORD(v70) = v70;
  v86 = v82 + v460 + (v70 >> 12);
  LODWORD(v70) = v86 ^ __ROR4__(v83, 16);
  v87 = v70;
  HIDWORD(v70) = v70;
  v88 = (v70 >> 8) + v84;
  LODWORD(v70) = v54 ^ __ROR4__(v51, 12);
  v89 = v70;
  HIDWORD(v70) = v70;
  v90 = v62 + v473 + (v70 >> 7);
  LODWORD(v70) = v90 ^ __ROR4__(v69, 8);
  v91 = v70;
  HIDWORD(v70) = v70;
  v92 = (v70 >> 16) + v47;
  LODWORD(v70) = v92 ^ __ROR4__(v89, 7);
  v93 = v70;
  HIDWORD(v70) = v70;
  v94 = v90 + *a2 + (v70 >> 12);
  HIDWORD(v70) = v75;
  LODWORD(v70) = v75;
  v95 = v67 + v472 + (v70 >> 7);
  LODWORD(v70) = v95 ^ __ROR4__(v46, 8);
  v96 = v70;
  HIDWORD(v70) = v70;
  v97 = (v70 >> 16) + v54;
  v468 = v56;
  LODWORD(v70) = v97 ^ __ROR4__(v75, 7);
  v98 = v70;
  HIDWORD(v70) = v70;
  v99 = v95 + v56 + (v70 >> 12);
  LODWORD(v70) = __ROR4__(v91, 16);
  v100 = v94 ^ v70;
  v102 = __PAIR64__(v94 ^ (unsigned int)v70, __ROR4__(v96, 16));
  v101 = v99 ^ v102;
  LODWORD(v102) = v100;
  v103 = v102 >> 8;
  HIDWORD(v102) = v101;
  LODWORD(v102) = v101;
  v104 = v103 + v92;
  v105 = (v102 >> 8) + v97;
  LODWORD(v102) = v88 ^ __ROR4__(v85, 12);
  v106 = v102;
  HIDWORD(v102) = v102;
  LODWORD(v15) = v15 + v469 + (v102 >> 7);
  v107 = v104 ^ __ROR4__(v93, 12);
  LODWORD(v102) = v15 ^ __ROR4__(v101, 8);
  v108 = v102;
  HIDWORD(v102) = v102;
  v109 = (v102 >> 16) + v104;
  LODWORD(v102) = v109 ^ __ROR4__(v106, 7);
  v110 = v102;
  HIDWORD(v102) = v102;
  v111 = v15 + v459 + (v102 >> 12);
  LODWORD(v102) = v111 ^ __ROR4__(v108, 16);
  v112 = v102;
  HIDWORD(v102) = v102;
  v113 = (v102 >> 8) + v109;
  v465 = v55;
  HIDWORD(v102) = v107;
  LODWORD(v102) = v107;
  LODWORD(v15) = v86 + v55 + (v102 >> 7);
  v114 = v105 ^ __ROR4__(v98, 12);
  LODWORD(v102) = v15 ^ __ROR4__(v79, 8);
  v115 = v102;
  HIDWORD(v102) = v102;
  v116 = (v102 >> 16) + v105;
  LODWORD(v102) = v116 ^ __ROR4__(v107, 7);
  v117 = v102;
  HIDWORD(v102) = v102;
  v118 = v15 + v470 + (v102 >> 12);
  LODWORD(v102) = v118 ^ __ROR4__(v115, 16);
  v119 = v102;
  HIDWORD(v102) = v102;
  v120 = (v102 >> 8) + v116;
  HIDWORD(v102) = v114;
  LODWORD(v102) = v114;
  LODWORD(v15) = v94 + v463 + (v102 >> 7);
  v121 = v80 ^ __ROR4__(v78, 12);
  LODWORD(v102) = v15 ^ __ROR4__(v87, 8);
  v122 = v102;
  HIDWORD(v102) = v102;
  v123 = (v102 >> 16) + v80;
  LODWORD(v102) = v123 ^ __ROR4__(v114, 7);
  v124 = v102;
  HIDWORD(v102) = v102;
  v125 = v15 + v464 + (v102 >> 12);
  HIDWORD(v102) = v121;
  LODWORD(v102) = v121;
  LODWORD(v15) = v99 + v458 + (v102 >> 7);
  LODWORD(v102) = v15 ^ __ROR4__(v100, 8);
  v126 = v102;
  HIDWORD(v102) = v102;
  v127 = (v102 >> 16) + v88;
  LODWORD(v102) = v127 ^ __ROR4__(v121, 7);
  v128 = v102;
  HIDWORD(v102) = v102;
  v129 = v15 + v462 + (v102 >> 12);
  LODWORD(v102) = __ROR4__(v122, 16);
  v130 = v125 ^ v102;
  v132 = __PAIR64__(v125 ^ (unsigned int)v102, __ROR4__(v126, 16));
  v131 = v129 ^ v132;
  LODWORD(v132) = v130;
  v133 = v132 >> 8;
  HIDWORD(v132) = v131;
  LODWORD(v132) = v131;
  v134 = v133 + v123;
  v135 = (v132 >> 8) + v127;
  LODWORD(v132) = v135 ^ __ROR4__(v128, 12);
  v136 = v132;
  HIDWORD(v132) = v132;
  v137 = v111 + v471 + (v132 >> 7);
  v138 = v134 ^ __ROR4__(v124, 12);
  LODWORD(v132) = v137 ^ __ROR4__(v119, 8);
  v139 = v132;
  HIDWORD(v132) = v132;
  LODWORD(v15) = (v132 >> 16) + v134;
  LODWORD(v132) = v15 ^ __ROR4__(v136, 7);
  v140 = v132;
  HIDWORD(v132) = v132;
  v141 = v137 + v472 + (v132 >> 12);
  LODWORD(v132) = v141 ^ __ROR4__(v139, 16);
  v142 = v132;
  HIDWORD(v132) = v132;
  v143 = (v132 >> 8) + v15;
  LODWORD(v132) = v113 ^ __ROR4__(v110, 12);
  LODWORD(v15) = v132;
  HIDWORD(v132) = v132;
  v144 = v118 + v460 + (v132 >> 7);
  LODWORD(v132) = v144 ^ __ROR4__(v130, 8);
  v145 = v132;
  HIDWORD(v132) = v132;
  v146 = (v132 >> 16) + v135;
  LODWORD(v132) = v146 ^ __ROR4__(v15, 7);
  v147 = v132;
  HIDWORD(v132) = v132;
  v148 = v144 + v55 + (v132 >> 12);
  LODWORD(v132) = v148 ^ __ROR4__(v145, 16);
  v149 = v132;
  HIDWORD(v132) = v132;
  v150 = (v132 >> 8) + v146;
  LODWORD(v132) = v120 ^ __ROR4__(v117, 12);
  LODWORD(v15) = v132;
  HIDWORD(v132) = v132;
  v151 = v125 + v56 + (v132 >> 7);
  LODWORD(v132) = v151 ^ __ROR4__(v131, 8);
  v152 = v132;
  HIDWORD(v132) = v132;
  v153 = (v132 >> 16) + v113;
  LODWORD(v132) = v153 ^ __ROR4__(v15, 7);
  v154 = v132;
  HIDWORD(v132) = v132;
  v155 = v151 + v16 + (v132 >> 12);
  HIDWORD(v132) = v138;
  LODWORD(v132) = v138;
  LODWORD(v15) = v129 + v473 + (v132 >> 7);
  LODWORD(v132) = v15 ^ __ROR4__(v112, 8);
  v156 = v132;
  HIDWORD(v132) = v132;
  v157 = (v132 >> 16) + v120;
  LODWORD(v132) = v157 ^ __ROR4__(v138, 7);
  v158 = v132;
  HIDWORD(v132) = v132;
  v159 = v15 + v464 + (v132 >> 12);
  LODWORD(v132) = __ROR4__(v152, 16);
  LODWORD(v15) = v155 ^ v132;
  v161 = __PAIR64__(v155 ^ (unsigned int)v132, __ROR4__(v156, 16));
  v160 = v159 ^ v161;
  LODWORD(v161) = v15;
  v162 = v161 >> 8;
  HIDWORD(v161) = v160;
  LODWORD(v161) = v160;
  v163 = v162 + v153;
  v164 = (v161 >> 8) + v157;
  LODWORD(v161) = v150 ^ __ROR4__(v147, 12);
  v165 = v161;
  HIDWORD(v161) = v161;
  v166 = v141 + v466 + (v161 >> 7);
  v167 = v163 ^ __ROR4__(v154, 12);
  LODWORD(v161) = v166 ^ __ROR4__(v160, 8);
  v168 = v161;
  HIDWORD(v161) = v161;
  v169 = (v161 >> 16) + v163;
  LODWORD(v161) = v169 ^ __ROR4__(v165, 7);
  v170 = v161;
  HIDWORD(v161) = v161;
  v171 = v166 + v470 + (v161 >> 12);
  LODWORD(v161) = v171 ^ __ROR4__(v168, 16);
  v172 = v161;
  HIDWORD(v161) = v161;
  v173 = (v161 >> 8) + v169;
  HIDWORD(v161) = v167;
  LODWORD(v161) = v167;
  v174 = v148 + v463 + (v161 >> 7);
  v175 = v164 ^ __ROR4__(v158, 12);
  LODWORD(v161) = v174 ^ __ROR4__(v142, 8);
  v176 = v161;
  HIDWORD(v161) = v161;
  v177 = (v161 >> 16) + v164;
  LODWORD(v161) = v177 ^ __ROR4__(v167, 7);
  v178 = v161;
  HIDWORD(v161) = v161;
  v179 = v174 + *a2 + (v161 >> 12);
  LODWORD(v161) = v179 ^ __ROR4__(v176, 16);
  v180 = v161;
  HIDWORD(v161) = v161;
  v181 = (v161 >> 8) + v177;
  HIDWORD(v161) = v175;
  LODWORD(v161) = v175;
  v182 = v155 + v459 + (v161 >> 7);
  v183 = v143 ^ __ROR4__(v140, 12);
  LODWORD(v161) = v182 ^ __ROR4__(v149, 8);
  v184 = v161;
  HIDWORD(v161) = v161;
  v185 = (v161 >> 16) + v143;
  LODWORD(v161) = v185 ^ __ROR4__(v175, 7);
  v186 = v161;
  HIDWORD(v161) = v161;
  v187 = v182 + v458 + (v161 >> 12);
  HIDWORD(v161) = v183;
  LODWORD(v161) = v183;
  v188 = v159 + v462 + (v161 >> 7);
  LODWORD(v161) = v188 ^ __ROR4__(v15, 8);
  v189 = v161;
  HIDWORD(v161) = v161;
  v190 = (v161 >> 16) + v150;
  LODWORD(v161) = v190 ^ __ROR4__(v183, 7);
  v191 = v161;
  HIDWORD(v161) = v161;
  LODWORD(v15) = v188 + v469 + (v161 >> 12);
  LODWORD(v161) = __ROR4__(v184, 16);
  v192 = v187 ^ v161;
  v194 = __PAIR64__(v187 ^ (unsigned int)v161, __ROR4__(v189, 16));
  v193 = v15 ^ v194;
  LODWORD(v194) = v192;
  v195 = v194 >> 8;
  HIDWORD(v194) = v193;
  LODWORD(v194) = v193;
  v196 = v195 + v185;
  v197 = (v194 >> 8) + v190;
  LODWORD(v194) = v197 ^ __ROR4__(v191, 12);
  v198 = v194;
  HIDWORD(v194) = v194;
  v199 = v171 + v460 + (v194 >> 7);
  v200 = v196 ^ __ROR4__(v186, 12);
  LODWORD(v194) = v199 ^ __ROR4__(v180, 8);
  v201 = v194;
  HIDWORD(v194) = v194;
  v202 = (v194 >> 16) + v196;
  LODWORD(v194) = v202 ^ __ROR4__(v198, 7);
  v203 = v194;
  HIDWORD(v194) = v194;
  v204 = v199 + v473 + (v194 >> 12);
  LODWORD(v194) = v204 ^ __ROR4__(v201, 16);
  v205 = v194;
  HIDWORD(v194) = v194;
  v206 = (v194 >> 8) + v202;
  LODWORD(v194) = v173 ^ __ROR4__(v170, 12);
  v207 = v194;
  HIDWORD(v194) = v194;
  v208 = v179 + v55 + (v194 >> 7);
  LODWORD(v194) = v208 ^ __ROR4__(v192, 8);
  v209 = v194;
  HIDWORD(v194) = v194;
  v210 = (v194 >> 16) + v197;
  LODWORD(v194) = v210 ^ __ROR4__(v207, 7);
  v211 = v194;
  HIDWORD(v194) = v194;
  v212 = v208 + v463 + (v194 >> 12);
  LODWORD(v194) = v212 ^ __ROR4__(v209, 16);
  v213 = v194;
  HIDWORD(v194) = v194;
  v214 = (v194 >> 8) + v210;
  LODWORD(v194) = v181 ^ __ROR4__(v178, 12);
  v215 = v194;
  HIDWORD(v194) = v194;
  v216 = v187 + v464 + (v194 >> 7);
  LODWORD(v194) = v216 ^ __ROR4__(v193, 8);
  v217 = v194;
  HIDWORD(v194) = v194;
  v218 = (v194 >> 16) + v173;
  LODWORD(v194) = v218 ^ __ROR4__(v215, 7);
  v219 = v194;
  HIDWORD(v194) = v194;
  v220 = v216 + v471 + (v194 >> 12);
  HIDWORD(v194) = v200;
  LODWORD(v194) = v200;
  LODWORD(v15) = v15 + v56 + (v194 >> 7);
  LODWORD(v194) = v15 ^ __ROR4__(v172, 8);
  v221 = v194;
  HIDWORD(v194) = v194;
  v222 = (v194 >> 16) + v181;
  LODWORD(v194) = v222 ^ __ROR4__(v200, 7);
  v223 = v194;
  HIDWORD(v194) = v194;
  v224 = v15 + v458 + (v194 >> 12);
  LODWORD(v194) = __ROR4__(v217, 16);
  v225 = v220 ^ v194;
  v226 = __PAIR64__(v220 ^ (unsigned int)v194, __ROR4__(v221, 16));
  LODWORD(v15) = v224 ^ v226;
  LODWORD(v226) = v225;
  v227 = v226 >> 8;
  HIDWORD(v226) = v15;
  LODWORD(v226) = v15;
  v228 = v227 + v218;
  v229 = (v226 >> 8) + v222;
  LODWORD(v226) = v214 ^ __ROR4__(v211, 12);
  v230 = v226;
  HIDWORD(v226) = v226;
  v231 = v204 + v472 + (v226 >> 7);
  v232 = v228 ^ __ROR4__(v219, 12);
  LODWORD(v226) = v231 ^ __ROR4__(v15, 8);
  v233 = v226;
  HIDWORD(v226) = v226;
  v234 = (v226 >> 16) + v228;
  LODWORD(v226) = v234 ^ __ROR4__(v230, 7);
  v235 = v226;
  HIDWORD(v226) = v226;
  LODWORD(v15) = v231 + *a2 + (v226 >> 12);
  LODWORD(v226) = v15 ^ __ROR4__(v233, 16);
  v236 = v226;
  HIDWORD(v226) = v226;
  v237 = (v226 >> 8) + v234;
  HIDWORD(v226) = v232;
  LODWORD(v226) = v232;
  v238 = v212 + v459 + (v226 >> 7);
  v239 = v229 ^ __ROR4__(v223, 12);
  LODWORD(v226) = v238 ^ __ROR4__(v205, 8);
  v240 = v226;
  HIDWORD(v226) = v226;
  v241 = (v226 >> 16) + v229;
  LODWORD(v226) = v241 ^ __ROR4__(v232, 7);
  v242 = v226;
  HIDWORD(v226) = v226;
  v243 = v238 + v16 + (v226 >> 12);
  LODWORD(v226) = v243 ^ __ROR4__(v240, 16);
  v244 = v226;
  HIDWORD(v226) = v226;
  v245 = (v226 >> 8) + v241;
  HIDWORD(v226) = v239;
  LODWORD(v226) = v239;
  v246 = v220 + v470 + (v226 >> 7);
  v247 = v206 ^ __ROR4__(v203, 12);
  LODWORD(v226) = v246 ^ __ROR4__(v213, 8);
  v248 = v226;
  HIDWORD(v226) = v226;
  v249 = (v226 >> 16) + v206;
  LODWORD(v226) = v249 ^ __ROR4__(v239, 7);
  v250 = v226;
  HIDWORD(v226) = v226;
  v251 = v246 + v462 + (v226 >> 12);
  HIDWORD(v226) = v247;
  LODWORD(v226) = v247;
  v252 = v224 + v469 + (v226 >> 7);
  LODWORD(v226) = v252 ^ __ROR4__(v225, 8);
  v253 = v226;
  HIDWORD(v226) = v226;
  v254 = (v226 >> 16) + v214;
  LODWORD(v226) = v254 ^ __ROR4__(v247, 7);
  v255 = v226;
  HIDWORD(v226) = v226;
  v256 = v252 + v466 + (v226 >> 12);
  LODWORD(v226) = __ROR4__(v248, 16);
  v257 = v251 ^ v226;
  v259 = __PAIR64__(v251 ^ (unsigned int)v226, __ROR4__(v253, 16));
  v258 = v256 ^ v259;
  LODWORD(v259) = v257;
  v260 = v259 >> 8;
  HIDWORD(v259) = v258;
  LODWORD(v259) = v258;
  v261 = v260 + v249;
  v262 = (v259 >> 8) + v254;
  LODWORD(v259) = v262 ^ __ROR4__(v255, 12);
  v263 = v259;
  HIDWORD(v259) = v259;
  LODWORD(v15) = v15 + v55 + (v259 >> 7);
  v264 = v261 ^ __ROR4__(v250, 12);
  LODWORD(v259) = v15 ^ __ROR4__(v244, 8);
  v265 = v259;
  HIDWORD(v259) = v259;
  v266 = (v259 >> 16) + v261;
  LODWORD(v259) = v266 ^ __ROR4__(v263, 7);
  v267 = v259;
  HIDWORD(v259) = v259;
  v268 = v15 + v56 + (v259 >> 12);
  LODWORD(v259) = v268 ^ __ROR4__(v265, 16);
  v269 = v259;
  HIDWORD(v259) = v259;
  v270 = (v259 >> 8) + v266;
  LODWORD(v259) = v237 ^ __ROR4__(v235, 12);
  LODWORD(v15) = v259;
  HIDWORD(v259) = v259;
  v271 = v243 + v463 + (v259 >> 7);
  LODWORD(v259) = v271 ^ __ROR4__(v257, 8);
  v272 = v259;
  HIDWORD(v259) = v259;
  v273 = (v259 >> 16) + v262;
  LODWORD(v259) = v273 ^ __ROR4__(v15, 7);
  v274 = v259;
  HIDWORD(v259) = v259;
  v275 = v271 + v459 + (v259 >> 12);
  LODWORD(v259) = v275 ^ __ROR4__(v272, 16);
  v276 = v259;
  HIDWORD(v259) = v259;
  v277 = (v259 >> 8) + v273;
  LODWORD(v259) = v245 ^ __ROR4__(v242, 12);
  LODWORD(v15) = v259;
  HIDWORD(v259) = v259;
  v278 = v251 + v458 + (v259 >> 7);
  LODWORD(v259) = v278 ^ __ROR4__(v258, 8);
  v279 = v259;
  HIDWORD(v259) = v259;
  v280 = (v259 >> 16) + v237;
  LODWORD(v259) = v280 ^ __ROR4__(v15, 7);
  v281 = v259;
  HIDWORD(v259) = v259;
  v282 = v278 + v460 + (v259 >> 12);
  HIDWORD(v259) = v264;
  LODWORD(v259) = v264;
  LODWORD(v15) = v256 + v464 + (v259 >> 7);
  LODWORD(v259) = v15 ^ __ROR4__(v236, 8);
  v283 = v259;
  HIDWORD(v259) = v259;
  v284 = (v259 >> 16) + v245;
  LODWORD(v259) = v284 ^ __ROR4__(v264, 7);
  v285 = v259;
  HIDWORD(v259) = v259;
  v286 = v15 + v462 + (v259 >> 12);
  LODWORD(v259) = __ROR4__(v279, 16);
  LODWORD(v15) = v282 ^ v259;
  v288 = __PAIR64__(v282 ^ (unsigned int)v259, __ROR4__(v283, 16));
  v287 = v286 ^ v288;
  LODWORD(v288) = v15;
  v289 = v288 >> 8;
  HIDWORD(v288) = v287;
  LODWORD(v288) = v287;
  v290 = v289 + v280;
  v291 = (v288 >> 8) + v284;
  LODWORD(v288) = v277 ^ __ROR4__(v274, 12);
  v292 = v288;
  HIDWORD(v288) = v288;
  v293 = v268 + v473 + (v288 >> 7);
  v294 = v290 ^ __ROR4__(v281, 12);
  LODWORD(v288) = v293 ^ __ROR4__(v287, 8);
  v295 = v288;
  HIDWORD(v288) = v288;
  v296 = (v288 >> 16) + v290;
  LODWORD(v288) = v296 ^ __ROR4__(v292, 7);
  v297 = v288;
  HIDWORD(v288) = v288;
  v298 = v293 + v16 + (v288 >> 12);
  LODWORD(v288) = v298 ^ __ROR4__(v295, 16);
  v299 = v288;
  HIDWORD(v288) = v288;
  v300 = (v288 >> 8) + v296;
  HIDWORD(v288) = v294;
  LODWORD(v288) = v294;
  v301 = v275 + v470 + (v288 >> 7);
  v302 = v291 ^ __ROR4__(v285, 12);
  LODWORD(v288) = v301 ^ __ROR4__(v269, 8);
  v303 = v288;
  HIDWORD(v288) = v288;
  v304 = (v288 >> 16) + v291;
  LODWORD(v288) = v304 ^ __ROR4__(v294, 7);
  v305 = v288;
  HIDWORD(v288) = v288;
  v306 = v301 + v471 + (v288 >> 12);
  LODWORD(v288) = v306 ^ __ROR4__(v303, 16);
  v307 = v288;
  HIDWORD(v288) = v288;
  v308 = (v288 >> 8) + v304;
  HIDWORD(v288) = v302;
  LODWORD(v288) = v302;
  v309 = v282 + *a2 + (v288 >> 7);
  v310 = v270 ^ __ROR4__(v267, 12);
  LODWORD(v288) = v309 ^ __ROR4__(v276, 8);
  v311 = v288;
  HIDWORD(v288) = v288;
  v312 = (v288 >> 16) + v270;
  LODWORD(v288) = v312 ^ __ROR4__(v302, 7);
  v313 = v288;
  HIDWORD(v288) = v288;
  v314 = v309 + v469 + (v288 >> 12);
  HIDWORD(v288) = v310;
  LODWORD(v288) = v310;
  v315 = v286 + v466 + (v288 >> 7);
  LODWORD(v288) = v315 ^ __ROR4__(v15, 8);
  v316 = v288;
  HIDWORD(v288) = v288;
  v317 = (v288 >> 16) + v277;
  LODWORD(v288) = v317 ^ __ROR4__(v310, 7);
  v318 = v288;
  HIDWORD(v288) = v288;
  LODWORD(v15) = v315 + v472 + (v288 >> 12);
  LODWORD(v288) = __ROR4__(v311, 16);
  v319 = v314 ^ v288;
  v321 = __PAIR64__(v314 ^ (unsigned int)v288, __ROR4__(v316, 16));
  v320 = v15 ^ v321;
  LODWORD(v321) = v319;
  v322 = v321 >> 8;
  HIDWORD(v321) = v320;
  LODWORD(v321) = v320;
  v323 = v322 + v312;
  v324 = (v321 >> 8) + v317;
  LODWORD(v321) = v324 ^ __ROR4__(v318, 12);
  v325 = v321;
  HIDWORD(v321) = v321;
  v326 = v298 + v463 + (v321 >> 7);
  v327 = v323 ^ __ROR4__(v313, 12);
  LODWORD(v321) = v326 ^ __ROR4__(v307, 8);
  v328 = v321;
  HIDWORD(v321) = v321;
  v329 = (v321 >> 16) + v323;
  LODWORD(v321) = v329 ^ __ROR4__(v325, 7);
  v330 = v321;
  HIDWORD(v321) = v321;
  v331 = v326 + v464 + (v321 >> 12);
  LODWORD(v321) = v331 ^ __ROR4__(v328, 16);
  v332 = v321;
  HIDWORD(v321) = v321;
  v333 = (v321 >> 8) + v329;
  LODWORD(v321) = v300 ^ __ROR4__(v297, 12);
  v334 = v321;
  HIDWORD(v321) = v321;
  v335 = v306 + v459 + (v321 >> 7);
  LODWORD(v321) = v335 ^ __ROR4__(v319, 8);
  v336 = v321;
  HIDWORD(v321) = v321;
  v337 = (v321 >> 16) + v324;
  LODWORD(v321) = v337 ^ __ROR4__(v334, 7);
  v338 = v321;
  HIDWORD(v321) = v321;
  v339 = v335 + v470 + (v321 >> 12);
  LODWORD(v321) = v339 ^ __ROR4__(v336, 16);
  v340 = v321;
  HIDWORD(v321) = v321;
  v341 = (v321 >> 8) + v337;
  LODWORD(v321) = v308 ^ __ROR4__(v305, 12);
  v342 = v321;
  HIDWORD(v321) = v321;
  v343 = v314 + v462 + (v321 >> 7);
  LODWORD(v321) = v343 ^ __ROR4__(v320, 8);
  v344 = v321;
  HIDWORD(v321) = v321;
  v345 = (v321 >> 16) + v300;
  LODWORD(v321) = v345 ^ __ROR4__(v342, 7);
  v346 = v321;
  HIDWORD(v321) = v321;
  v347 = v343 + v55 + (v321 >> 12);
  HIDWORD(v321) = v327;
  LODWORD(v321) = v327;
  LODWORD(v15) = v15 + v458 + (v321 >> 7);
  LODWORD(v321) = v15 ^ __ROR4__(v299, 8);
  v348 = v321;
  HIDWORD(v321) = v321;
  v349 = (v321 >> 16) + v308;
  LODWORD(v321) = v349 ^ __ROR4__(v327, 7);
  v350 = v321;
  HIDWORD(v321) = v321;
  v351 = v15 + v469 + (v321 >> 12);
  LODWORD(v321) = __ROR4__(v344, 16);
  LODWORD(v15) = v347 ^ v321;
  v353 = __PAIR64__(v347 ^ (unsigned int)v321, __ROR4__(v348, 16));
  v352 = v351 ^ v353;
  LODWORD(v353) = v15;
  v354 = v353 >> 8;
  HIDWORD(v353) = v352;
  LODWORD(v353) = v352;
  v355 = v354 + v345;
  v356 = (v353 >> 8) + v349;
  LODWORD(v353) = v341 ^ __ROR4__(v338, 12);
  v357 = v353;
  HIDWORD(v353) = v353;
  v358 = v331 + v56 + (v353 >> 7);
  v359 = v355 ^ __ROR4__(v346, 12);
  LODWORD(v353) = v358 ^ __ROR4__(v352, 8);
  v360 = v353;
  HIDWORD(v353) = v353;
  v361 = (v353 >> 16) + v355;
  LODWORD(v353) = v361 ^ __ROR4__(v357, 7);
  v362 = v353;
  HIDWORD(v353) = v353;
  v363 = v358 + v471 + (v353 >> 12);
  LODWORD(v353) = v363 ^ __ROR4__(v360, 16);
  v364 = v353;
  HIDWORD(v353) = v353;
  v365 = (v353 >> 8) + v361;
  HIDWORD(v353) = v359;
  LODWORD(v353) = v359;
  v366 = v339 + *a2 + (v353 >> 7);
  v367 = v356 ^ __ROR4__(v350, 12);
  LODWORD(v353) = v366 ^ __ROR4__(v332, 8);
  v368 = v353;
  HIDWORD(v353) = v353;
  v369 = (v353 >> 16) + v356;
  LODWORD(v353) = v369 ^ __ROR4__(v359, 7);
  v370 = v353;
  HIDWORD(v353) = v353;
  v371 = v366 + v460 + (v353 >> 12);
  LODWORD(v353) = v371 ^ __ROR4__(v368, 16);
  v372 = v353;
  HIDWORD(v353) = v353;
  v373 = (v353 >> 8) + v369;
  HIDWORD(v353) = v367;
  LODWORD(v353) = v367;
  v374 = v347 + v16 + (v353 >> 7);
  v375 = v333 ^ __ROR4__(v330, 12);
  LODWORD(v353) = v374 ^ __ROR4__(v340, 8);
  v376 = v353;
  HIDWORD(v353) = v353;
  v377 = (v353 >> 16) + v333;
  LODWORD(v353) = v377 ^ __ROR4__(v367, 7);
  v378 = v353;
  HIDWORD(v353) = v353;
  v379 = v374 + v466 + (v353 >> 12);
  HIDWORD(v353) = v375;
  LODWORD(v353) = v375;
  v380 = v351 + v472 + (v353 >> 7);
  LODWORD(v353) = v380 ^ __ROR4__(v15, 8);
  v381 = v353;
  HIDWORD(v353) = v353;
  v382 = (v353 >> 16) + v341;
  LODWORD(v353) = v382 ^ __ROR4__(v375, 7);
  v383 = v353;
  HIDWORD(v353) = v353;
  LODWORD(v15) = v380 + v473 + (v353 >> 12);
  LODWORD(v353) = __ROR4__(v376, 16);
  v384 = v379 ^ v353;
  v386 = __PAIR64__(v379 ^ (unsigned int)v353, __ROR4__(v381, 16));
  v385 = v15 ^ v386;
  LODWORD(v386) = v384;
  v387 = v386 >> 8;
  HIDWORD(v386) = v385;
  LODWORD(v386) = v385;
  v388 = v387 + v377;
  v389 = (v386 >> 8) + v382;
  LODWORD(v386) = v389 ^ __ROR4__(v383, 12);
  v390 = v386;
  HIDWORD(v386) = v386;
  v391 = v363 + v459 + (v386 >> 7);
  v392 = v388 ^ __ROR4__(v378, 12);
  LODWORD(v386) = v391 ^ __ROR4__(v372, 8);
  v393 = v386;
  HIDWORD(v386) = v386;
  v394 = (v386 >> 16) + v388;
  LODWORD(v386) = v394 ^ __ROR4__(v390, 7);
  v395 = v386;
  HIDWORD(v386) = v386;
  v396 = v391 + v458 + (v386 >> 12);
  LODWORD(v386) = v396 ^ __ROR4__(v393, 16);
  v397 = v386;
  HIDWORD(v386) = v386;
  v398 = (v386 >> 8) + v394;
  LODWORD(v386) = v365 ^ __ROR4__(v362, 12);
  v399 = v386;
  HIDWORD(v386) = v386;
  v400 = v371 + v470 + (v386 >> 7);
  LODWORD(v386) = v400 ^ __ROR4__(v384, 8);
  v401 = v386;
  HIDWORD(v386) = v386;
  v402 = (v386 >> 16) + v389;
  v403 = v373 ^ __ROR4__(v370, 12);
  LODWORD(v386) = v402 ^ __ROR4__(v399, 7);
  v404 = v386;
  HIDWORD(v386) = v386;
  v405 = v400 + v467 + (v386 >> 12);
  LODWORD(v386) = v405 ^ __ROR4__(v401, 16);
  v406 = v386;
  HIDWORD(v386) = v386;
  v407 = (v386 >> 8) + v402;
  HIDWORD(v386) = v403;
  LODWORD(v386) = v403;
  v408 = v379 + v469 + (v386 >> 7);
  LODWORD(v386) = v408 ^ __ROR4__(v385, 8);
  v409 = v386;
  HIDWORD(v386) = v386;
  v410 = (v386 >> 16) + v365;
  LODWORD(v386) = v410 ^ __ROR4__(v403, 7);
  v411 = v386;
  HIDWORD(v386) = v386;
  v412 = v408 + v463 + (v386 >> 12);
  HIDWORD(v386) = v392;
  LODWORD(v386) = v392;
  LODWORD(v15) = v15 + v462 + (v386 >> 7);
  LODWORD(v386) = v15 ^ __ROR4__(v364, 8);
  v413 = v386;
  HIDWORD(v386) = v386;
  v414 = v386 >> 16;
  LODWORD(v386) = __ROR4__(v409, 16);
  v416 = v414 + v373;
  LODWORD(v386) = v412 ^ v386;
  v415 = v386;
  HIDWORD(v386) = v386;
  v417 = v386 >> 8;
  LODWORD(v386) = v416 ^ __ROR4__(v392, 7);
  v418 = v386;
  HIDWORD(v386) = v386;
  LODWORD(v15) = v15 + v466 + (v386 >> 12);
  LODWORD(v386) = v15 ^ __ROR4__(v413, 16);
  v419 = v386;
  HIDWORD(v386) = v386;
  v420 = v417 + v410;
  v421 = (v386 >> 8) + v416;
  LODWORD(v386) = v407 ^ __ROR4__(v404, 12);
  v422 = v386;
  HIDWORD(v386) = v386;
  v423 = v420 ^ __ROR4__(v411, 12);
  v424 = v396 + v464 + (v386 >> 7);
  LODWORD(v386) = v424 ^ __ROR4__(v419, 8);
  v425 = v386;
  HIDWORD(v386) = v386;
  v426 = (v386 >> 16) + v420;
  LODWORD(v386) = v426 ^ __ROR4__(v422, 7);
  v427 = v386;
  HIDWORD(v386) = v386;
  v428 = v424 + v460 + (v386 >> 12);
  LODWORD(v386) = v428 ^ __ROR4__(v425, 16);
  v429 = v386;
  HIDWORD(v386) = v386;
  v430 = (v386 >> 8) + v426;
  HIDWORD(v386) = v423;
  LODWORD(v386) = v423;
  v431 = v421 ^ __ROR4__(v418, 12);
  v432 = v405 + v461 + (v386 >> 7);
  LODWORD(v386) = v432 ^ __ROR4__(v397, 8);
  v433 = v386;
  HIDWORD(v386) = v386;
  v434 = (v386 >> 16) + v421;
  LODWORD(v386) = v434 ^ __ROR4__(v423, 7);
  v435 = v386;
  HIDWORD(v386) = v386;
  v436 = v432 + v465 + (v386 >> 12);
  LODWORD(v386) = v436 ^ __ROR4__(v433, 16);
  v437 = v386;
  HIDWORD(v386) = v386;
  v438 = (v386 >> 8) + v434;
  HIDWORD(v386) = v431;
  LODWORD(v386) = v431;
  v439 = v398 ^ __ROR4__(v395, 12);
  v440 = v412 + v471 + (v386 >> 7);
  LODWORD(v386) = v440 ^ __ROR4__(v406, 8);
  v441 = v386;
  HIDWORD(v386) = v386;
  v442 = (v386 >> 16) + v398;
  LODWORD(v386) = v442 ^ __ROR4__(v431, 7);
  v443 = v386;
  HIDWORD(v386) = v386;
  v444 = v440 + v472 + (v386 >> 12);
  HIDWORD(v386) = v439;
  LODWORD(v386) = v439;
  v445 = v15 + v473 + (v386 >> 7);
  LODWORD(v386) = v445 ^ __ROR4__(v415, 8);
  v446 = v386;
  HIDWORD(v386) = v386;
  v447 = v386 >> 16;
  LODWORD(v386) = __ROR4__(v441, 16);
  v448 = v447 + v407;
  LODWORD(v386) = v444 ^ v386;
  LODWORD(v15) = v386;
  HIDWORD(v386) = v386;
  v449 = v386 >> 8;
  LODWORD(v386) = v448 ^ __ROR4__(v439, 7);
  v450 = v386;
  HIDWORD(v386) = v386;
  v452 = v445 + v468 + (v386 >> 12);
  LODWORD(v386) = v452 ^ __ROR4__(v446, 16);
  v453 = v386;
  HIDWORD(v386) = v386;
  v454 = v449 + v442;
  v455 = (v386 >> 8) + v448;
  *(_DWORD *)a6 = (v449 + v442) ^ v428;
  *(_BYTE *)(a6 + 5) = (unsigned __int16)(v455 ^ v436) >> 8;
  *(_BYTE *)(a6 + 6) = (v455 ^ v436) >> 16;
  *(_BYTE *)(a6 + 4) = v455 ^ v436;
  *(_BYTE *)(a6 + 7) = (v455 ^ v436) >> 24;
  *(_BYTE *)(a6 + 9) = (unsigned __int16)(v430 ^ v444) >> 8;
  *(_BYTE *)(a6 + 10) = (v430 ^ v444) >> 16;
  *(_BYTE *)(a6 + 8) = v430 ^ v444;
  *(_BYTE *)(a6 + 11) = (v430 ^ v444) >> 24;
  *(_BYTE *)(a6 + 13) = (unsigned __int16)(v438 ^ v452) >> 8;
  *(_BYTE *)(a6 + 14) = (v438 ^ v452) >> 16;
  LODWORD(v386) = v455 ^ __ROR4__(v450, 12);
  HIDWORD(v386) = v386;
  v456 = v386 >> 7;
  *(_BYTE *)(a6 + 12) = v438 ^ v452;
  *(_BYTE *)(a6 + 15) = (v438 ^ v452) >> 24;
  LODWORD(v386) = __ROR4__(v437, 8);
  v457 = v456 ^ v386;
  *(_BYTE *)(a6 + 17) = (unsigned __int16)(v456 ^ v386) >> 8;
  *(_BYTE *)(a6 + 18) = (v456 ^ (unsigned int)v386) >> 16;
  LODWORD(v386) = v430 ^ __ROR4__(v427, 12);
  HIDWORD(v386) = v386;
  *(_BYTE *)(a6 + 16) = v457;
  *(_BYTE *)(a6 + 19) = HIBYTE(v457);
  *(_DWORD *)(a6 + 20) = (v386 >> 7) ^ __ROR4__(v15, 8);
  LODWORD(v386) = v438 ^ __ROR4__(v435, 12);
  HIDWORD(v386) = v386;
  *(_DWORD *)(a6 + 24) = (v386 >> 7) ^ __ROR4__(v453, 8);
  LODWORD(v386) = v454 ^ __ROR4__(v443, 12);
  HIDWORD(v386) = v386;
  *(_DWORD *)(a6 + 28) = (v386 >> 7) ^ __ROR4__(v429, 8);
  *(_DWORD *)(a6 + 32) = v454 ^ *a1;
  *(_DWORD *)(a6 + 36) = v455 ^ a1[1];
  *(_DWORD *)(a6 + 40) = v430 ^ a1[2];
  *(_DWORD *)(a6 + 44) = v438 ^ a1[3];
  *(_DWORD *)(a6 + 48) = a1[4] ^ __ROR4__(v437, 8);
  *(_DWORD *)(a6 + 52) = a1[5] ^ __ROR4__(v15, 8);
  *(_DWORD *)(a6 + 56) = a1[6] ^ __ROR4__(v453, 8);
  *(_DWORD *)(a6 + 60) = a1[7] ^ __ROR4__(v429, 8);
  return v468;
}
