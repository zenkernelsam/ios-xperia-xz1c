// _blake3_compress_in_place_portable @ 0x100249a1c
__int64 __fastcall blake3_compress_in_place_portable(int *a1, int *a2, int a3, __int64 a4, int a5)
{
  int v5; // w10
  int v6; // w11
  int v7; // w8
  unsigned __int64 v8; // t2
  int v9; // w6
  int v10; // w5
  int v11; // w16
  int v12; // w14
  int v13; // w10
  int v14; // w9
  int v15; // w12
  int v16; // w11
  int v17; // w17
  int v18; // w22
  int v19; // w19
  int v20; // w9
  int v21; // w11
  int v22; // w7
  int v23; // w15
  int v24; // w8
  int v25; // w2
  int v26; // w20
  int v27; // w15
  int v28; // w8
  int v29; // w23
  int v30; // w20
  int v31; // w21
  int v32; // w25
  int v33; // w12
  int v34; // w24
  int v35; // w27
  int v36; // w30
  int v37; // w10
  int v38; // w6
  int v39; // w11
  int v40; // w12
  int v41; // w28
  int v42; // w16
  int v43; // w24
  int v44; // w26
  int v45; // w7
  int v46; // w20
  int v47; // w13
  int v48; // w9
  int v49; // w11
  int v50; // w12
  int v51; // w25
  int v52; // w15
  int v53; // w27
  int v54; // w9
  int v55; // w21
  int v56; // w2
  int v57; // w16
  int v58; // w8
  int v59; // w11
  int v60; // w22
  int v61; // w10
  int v62; // w25
  int v63; // w28
  int v64; // w8
  int v65; // w23
  int v66; // w19
  int v67; // w11
  int v68; // w12
  int v69; // w30
  int v70; // w22
  unsigned __int64 v71; // t2
  int v72; // w23
  int v73; // w10
  int v74; // w8
  int v75; // w11
  int v76; // w23
  int v77; // w25
  int v78; // w26
  int v79; // w10
  int v80; // w19
  int v81; // w9
  int v82; // w26
  int v83; // w11
  int v84; // w10
  int v85; // w23
  int v86; // w27
  int v87; // w8
  int v88; // w30
  int v89; // w24
  int v90; // w27
  int v91; // w23
  int v92; // w8
  int v93; // w10
  int v94; // w13
  int v95; // w22
  int v96; // w8
  int v97; // w10
  int v98; // w12
  int v99; // w7
  int v100; // w21
  int v101; // w25
  int v102; // w28
  int v103; // w20
  int v104; // w12
  unsigned __int64 v105; // t2
  int v106; // w13
  int v107; // w13
  int v108; // w22
  int v109; // w7
  int v110; // w9
  int v111; // w8
  int v112; // w21
  int v113; // w13
  int v114; // w12
  int v115; // w9
  int v116; // w7
  int v117; // w21
  int v118; // w13
  int v119; // w25
  int v120; // w24
  int v121; // w22
  int v122; // w26
  int v123; // w30
  int v124; // w13
  int v125; // w24
  int v126; // w8
  int v127; // w10
  int v128; // w19
  int v129; // w11
  int v130; // w22
  int v131; // w27
  int v132; // w8
  int v133; // w20
  int v134; // w23
  int v135; // w10
  int v136; // w8
  int v137; // w25
  int v138; // w28
  unsigned __int64 v139; // t2
  int v140; // w19
  int v141; // w11
  int v142; // w19
  int v143; // w10
  int v144; // w9
  int v145; // w22
  int v146; // w20
  int v147; // w11
  int v148; // w3
  int v149; // w13
  int v150; // w23
  int v151; // w20
  int v152; // w10
  int v153; // w11
  int v154; // w12
  int v155; // w19
  int v156; // w30
  int v157; // w10
  int v158; // w25
  int v159; // w19
  int v160; // w11
  int v161; // w12
  int v162; // w26
  int v163; // w21
  int v164; // w27
  int v165; // w11
  int v166; // w8
  int v167; // w12
  int v168; // w7
  int v169; // w22
  int v170; // w28
  int v171; // w24
  int v172; // w8
  unsigned __int64 v173; // t2
  int v174; // w12
  int v175; // w12
  int v176; // w9
  int v177; // w7
  int v178; // w13
  int v179; // w27
  int v180; // w21
  int v181; // w12
  int v182; // w26
  int v183; // w8
  int v184; // w7
  int v185; // w21
  int v186; // w10
  int v187; // w12
  int v188; // w13
  int v189; // w9
  int v190; // w27
  int v191; // w30
  int v192; // w10
  int v193; // w23
  int v194; // w9
  int v195; // w11
  int v196; // w13
  int v197; // w14
  int v198; // w20
  int v199; // w12
  int v200; // w9
  int v201; // w22
  int v202; // w19
  int v203; // w11
  int v204; // w9
  int v205; // w13
  int v206; // w28
  unsigned __int64 v207; // t2
  int v208; // w22
  int v209; // w14
  int v210; // w22
  int v211; // w11
  int v212; // w8
  int v213; // w19
  int v214; // w20
  int v215; // w25
  int v216; // w14
  int v217; // w10
  int v218; // w24
  int v219; // w20
  int v220; // w8
  int v221; // w11
  int v222; // w13
  int v223; // w22
  int v224; // w26
  int v225; // w11
  int v226; // w25
  int v227; // w22
  int v228; // w8
  int v229; // w12
  int v230; // w13
  int v231; // w27
  int v232; // w30
  int v233; // w21
  int v234; // w8
  int v235; // w9
  int v236; // w12
  int v237; // w19
  int v238; // w8
  int v239; // w28
  int v240; // w9
  unsigned __int64 v241; // t2
  int v242; // w13
  int v243; // w13
  int v244; // w23
  int v245; // w12
  int v246; // w10
  int v247; // w27
  int v248; // w9
  int v249; // w13
  int v250; // w26
  int v251; // w12
  int v252; // w7
  int v253; // w10
  int v254; // w9
  int v255; // w11
  int v256; // w13
  int v257; // w19
  int v258; // w27
  int v259; // w30
  int v260; // w13
  int v261; // w23
  int v262; // w9
  int v263; // w14
  int v264; // w19
  int v265; // w20
  int v266; // w11
  int v267; // w9
  int v268; // w8
  int v269; // w21
  int v270; // w22
  int v271; // w14
  int v272; // w8
  int v273; // w25
  int v274; // w21
  unsigned __int64 v275; // t2
  int v276; // w19
  int v277; // w19
  int v278; // w22
  int v279; // w14
  int v280; // w12
  int v281; // w20
  int v282; // w13
  int v283; // w28
  int v284; // w19
  int v285; // w11
  int v286; // w24
  int v287; // w12
  int v288; // w13
  int v289; // w14
  int v290; // w25
  int v291; // w22
  int v292; // w13
  int v293; // w28
  int v294; // w25
  int v295; // w22
  int v296; // w14
  int v297; // w9
  int v298; // w21
  int v299; // w27
  int v300; // w14
  int v301; // w10
  int v302; // w8
  int v303; // w9
  int v304; // w7
  int v305; // w20
  int v306; // w8
  int v307; // w26
  int v308; // w9
  unsigned __int64 v309; // t2
  int v310; // w21
  int v311; // w21
  int v312; // w27
  int v313; // w13
  int v314; // w11
  int v315; // w14
  int v316; // w9
  int v317; // w21
  int v318; // w23
  int v319; // w11
  int v320; // w7
  int v321; // w21
  int v322; // w9
  int v323; // w13
  int v324; // w20
  int v325; // w24
  int v326; // w27
  int v327; // w9
  int v328; // w14
  int v329; // w24
  int v330; // w10
  int v331; // w19
  int v332; // w25
  int v333; // w12
  int v334; // w13
  int v335; // w20
  int v336; // w8
  int v337; // w10
  int v338; // w22
  int v339; // w19
  int v340; // w8
  int v341; // w26
  int v342; // w28
  unsigned __int64 v343; // t2
  int v344; // w10
  int v345; // w10
  int v346; // w12
  int v347; // w19
  int v348; // w11
  int v349; // w13
  int v350; // w14
  int v351; // w22
  int v352; // w19
  int v353; // w10
  int v354; // w25
  int v355; // w22
  int v356; // w11
  int v357; // w9
  int v358; // w14
  int v359; // w12
  int v360; // w30
  int v361; // w9
  int v362; // w26
  int v363; // w23
  int v364; // w11
  int v365; // w12
  int v366; // w14
  int v367; // w20
  int v368; // w21
  int v369; // w11
  int v370; // w8
  int v371; // w12
  int v372; // w7
  int v373; // w13
  int v374; // w8
  int v375; // w27
  int v376; // w12
  unsigned __int64 v377; // t2
  int v378; // w14
  int v379; // w14
  int v380; // w28
  int v381; // w7
  int v382; // w10
  int v383; // w21
  int v384; // w12
  int v385; // w14
  int v386; // w24
  int v387; // w10
  int v388; // w7
  int v389; // w20
  int v390; // w9
  int v391; // w12
  int v392; // w13
  int v393; // w14
  int v394; // w25
  int v395; // w28
  int v396; // w9
  int v397; // w21
  int v398; // w11
  int v399; // w13
  int v400; // w14
  int v401; // w19
  int v402; // w12
  int v403; // w22
  int v404; // w8
  int v405; // w11
  int v406; // w26
  int v407; // w13
  int v408; // w23
  int v409; // w14
  int v410; // w11
  unsigned __int64 v411; // t2
  int v412; // w8
  int v413; // w8
  int v414; // w26
  int v415; // w13
  int v416; // w10
  int v417; // w12
  int v418; // w9
  int v419; // w6
  int v420; // w1
  int v421; // w8
  int v422; // w19
  int v423; // w6
  int v424; // w9
  int v425; // w10
  int v426; // w13
  int v427; // w14
  int v428; // w24
  int v429; // w25
  int v430; // w10
  int v431; // w3
  int v432; // w13
  int v433; // w9
  int v434; // w11
  int v435; // w14
  int v436; // w20
  int v437; // w9
  int v438; // w4
  int v439; // w7
  int v440; // w2
  int v441; // w21
  int v442; // w22
  int v443; // w23
  int v444; // w11
  int v445; // w12
  int v446; // w14
  int v447; // w4
  int v448; // w15
  int v449; // w7
  int v450; // w8
  int v451; // w12
  int v452; // w14
  int v453; // w15
  int v454; // w8
  int v455; // w12
  int v456; // w16
  int v457; // w5
  int v458; // w10
  int v459; // w14
  int v460; // w4
  int v461; // w7
  int v462; // w10
  int v463; // w14
  int v464; // w17
  int v465; // w1
  int v466; // w9
  int v467; // w3
  int v468; // w4
  int v469; // w5
  int v470; // w9
  int v471; // w11
  int v472; // w2
  int v473; // w3
  int v474; // w13
  int v475; // w6
  int v476; // w1
  int v478; // w11
  int v479; // w2
  int v480; // w4
  int v481; // w13
  int v482; // w5
  int v483; // w8
  unsigned int v484; // w10
  unsigned __int64 v485; // t2
  int v486; // w8
  int v487; // w9
  unsigned __int64 v488; // t2
  int v489; // w8
  int v490; // w8
  unsigned __int64 v491; // t2
  int v492; // [xsp+4h] [xbp-ACh]
  int v494; // [xsp+14h] [xbp-9Ch]
  int v495; // [xsp+18h] [xbp-98h]
  int v496; // [xsp+1Ch] [xbp-94h]
  int v497; // [xsp+20h] [xbp-90h]
  int v498; // [xsp+24h] [xbp-8Ch]
  int v499; // [xsp+28h] [xbp-88h]
  int v500; // [xsp+2Ch] [xbp-84h]
  int v501; // [xsp+30h] [xbp-80h]
  int v502; // [xsp+34h] [xbp-7Ch]
  int v503; // [xsp+38h] [xbp-78h]
  int v504; // [xsp+3Ch] [xbp-74h]
  int v505; // [xsp+40h] [xbp-70h]
  unsigned int v506; // [xsp+44h] [xbp-6Ch]
  int v507; // [xsp+48h] [xbp-68h]
  int v508; // [xsp+4Ch] [xbp-64h]

  v504 = *a2;
  v501 = a2[1];
  v5 = a1[4];
  v6 = a1[5];
  v7 = *a1 + *a2 + v5;
  HIDWORD(v8) = v7 ^ a4;
  LODWORD(v8) = v7 ^ a4;
  v9 = (v8 >> 16) + 1779033703;
  v10 = v9 ^ v5;
  HIDWORD(v8) = v9 ^ v5;
  LODWORD(v8) = v9 ^ v5;
  v11 = v7 + v501 + (v8 >> 12);
  LODWORD(v8) = v11 ^ __ROR4__(v7 ^ a4, 16);
  v12 = v8;
  HIDWORD(v8) = v8;
  v13 = v8 >> 8;
  v499 = a2[2];
  v507 = a2[3];
  v14 = a1[1] + v499 + v6;
  HIDWORD(v8) = v14 ^ HIDWORD(a4);
  LODWORD(v8) = v14 ^ HIDWORD(a4);
  v15 = (v8 >> 16) - 1150833019;
  v16 = v15 ^ v6;
  HIDWORD(v8) = v16;
  LODWORD(v8) = v16;
  v17 = v14 + v507 + (v8 >> 12);
  LODWORD(v8) = v17 ^ __ROR4__(v14 ^ HIDWORD(a4), 16);
  v18 = v8;
  HIDWORD(v8) = v8;
  v19 = (v8 >> 8) + v15;
  LODWORD(v8) = v19 ^ __ROR4__(v16, 12);
  v20 = v8;
  HIDWORD(v8) = v8;
  v21 = v8 >> 7;
  v508 = a2[4];
  v496 = a2[5];
  v23 = a1[6];
  v22 = a1[7];
  v24 = a1[2] + v508 + v23;
  v25 = v24 ^ a3;
  HIDWORD(v8) = v25;
  LODWORD(v8) = v25;
  v26 = (v8 >> 16) + 1013904242;
  v27 = v26 ^ v23;
  HIDWORD(v8) = v27;
  LODWORD(v8) = v27;
  v28 = v24 + v496 + (v8 >> 12);
  LODWORD(v8) = v28 ^ __ROR4__(v25, 16);
  v29 = v8;
  HIDWORD(v8) = v8;
  v30 = (v8 >> 8) + v26;
  LODWORD(v8) = v30 ^ __ROR4__(v27, 12);
  v31 = v8;
  HIDWORD(v8) = v8;
  v32 = v8 >> 7;
  v503 = a2[7];
  v505 = a2[6];
  v33 = a1[3] + v505 + v22;
  HIDWORD(v8) = v33 ^ a5;
  LODWORD(v8) = v33 ^ a5;
  v34 = (v8 >> 16) - 1521486534;
  v35 = v34 ^ v22;
  HIDWORD(v8) = v34 ^ v22;
  LODWORD(v8) = v34 ^ v22;
  v36 = v33 + v503 + (v8 >> 12);
  v37 = v13 + v9;
  LODWORD(v8) = v36 ^ __ROR4__(v33 ^ a5, 16);
  HIDWORD(v8) = v8;
  v38 = v8 >> 8;
  v497 = a2[8];
  v498 = a2[9];
  v39 = v11 + v497 + v21;
  LODWORD(v8) = v39 ^ __ROR4__(v8, 8);
  v40 = v8;
  HIDWORD(v8) = v8;
  v41 = v38 + v34;
  v42 = (v8 >> 16) + v30;
  LODWORD(v8) = v42 ^ __ROR4__(v20, 7);
  v43 = v8;
  HIDWORD(v8) = v8;
  v44 = v39 + v498 + (v8 >> 12);
  LODWORD(v8) = v44 ^ __ROR4__(v40, 16);
  v45 = v8;
  HIDWORD(v8) = v8;
  v46 = (v8 >> 8) + v42;
  v47 = a2[10];
  v48 = v17 + v47 + v32;
  LODWORD(v8) = v48 ^ __ROR4__(v12, 8);
  v49 = v8;
  HIDWORD(v8) = v8;
  v50 = v8 >> 16;
  v51 = v41 ^ __ROR4__(v35, 12);
  LODWORD(v8) = (v50 + v41) ^ __ROR4__(v31, 7);
  v52 = v8;
  HIDWORD(v8) = v8;
  v492 = a2[11];
  v53 = v48 + v492 + (v8 >> 12);
  LODWORD(v8) = v53 ^ __ROR4__(v49, 16);
  v54 = v8;
  HIDWORD(v8) = v8;
  v55 = (v8 >> 8) + v50 + v41;
  v57 = a2[12];
  v56 = a2[13];
  HIDWORD(v8) = v51;
  LODWORD(v8) = v51;
  v58 = v28 + v57 + (v8 >> 7);
  v59 = v37 ^ __ROR4__(v10, 12);
  LODWORD(v8) = v58 ^ __ROR4__(v18, 8);
  v60 = v8;
  HIDWORD(v8) = v8;
  v61 = (v8 >> 16) + v37;
  LODWORD(v8) = v61 ^ __ROR4__(v51, 7);
  v62 = v8;
  HIDWORD(v8) = v8;
  v63 = v58 + v56 + (v8 >> 12);
  v500 = a2[14];
  HIDWORD(v8) = v59;
  LODWORD(v8) = v59;
  v64 = v36 + v500 + (v8 >> 7);
  LODWORD(v8) = v64 ^ __ROR4__(v29, 8);
  v65 = v8;
  HIDWORD(v8) = v8;
  v66 = (v8 >> 16) + v19;
  v494 = a2[15];
  LODWORD(v8) = v66 ^ __ROR4__(v59, 7);
  v67 = v8;
  HIDWORD(v8) = v8;
  v68 = v64 + v494 + (v8 >> 12);
  LODWORD(v8) = __ROR4__(v60, 16);
  v69 = v63 ^ v8;
  v71 = __PAIR64__(v63 ^ (unsigned int)v8, __ROR4__(v65, 16));
  v70 = v68 ^ v71;
  LODWORD(v71) = v69;
  v72 = v71 >> 8;
  HIDWORD(v71) = v70;
  LODWORD(v71) = v70;
  v73 = v72 + v61;
  v74 = (v71 >> 8) + v66;
  LODWORD(v71) = v74 ^ __ROR4__(v67, 12);
  v75 = v71;
  HIDWORD(v71) = v71;
  v76 = v44 + v499 + (v71 >> 7);
  v77 = v73 ^ __ROR4__(v62, 12);
  LODWORD(v71) = v76 ^ __ROR4__(v54, 8);
  v78 = v71;
  HIDWORD(v71) = v71;
  v79 = (v71 >> 16) + v73;
  LODWORD(v71) = v79 ^ __ROR4__(v75, 7);
  v80 = v71;
  HIDWORD(v71) = v71;
  v81 = v76 + v505 + (v71 >> 12);
  LODWORD(v71) = v81 ^ __ROR4__(v78, 16);
  v82 = v71;
  HIDWORD(v71) = v71;
  v83 = (v71 >> 8) + v79;
  LODWORD(v71) = v46 ^ __ROR4__(v43, 12);
  v84 = v71;
  HIDWORD(v71) = v71;
  v85 = v53 + v507 + (v71 >> 7);
  LODWORD(v71) = v85 ^ __ROR4__(v69, 8);
  v86 = v71;
  HIDWORD(v71) = v71;
  v87 = (v71 >> 16) + v74;
  LODWORD(v71) = v87 ^ __ROR4__(v84, 7);
  v88 = v71;
  HIDWORD(v71) = v71;
  v89 = v85 + v47 + (v71 >> 12);
  LODWORD(v71) = v89 ^ __ROR4__(v86, 16);
  v90 = v71;
  HIDWORD(v71) = v71;
  v91 = (v71 >> 8) + v87;
  LODWORD(v71) = v55 ^ __ROR4__(v52, 12);
  v92 = v71;
  HIDWORD(v71) = v71;
  v93 = v63 + v503 + (v71 >> 7);
  LODWORD(v71) = v93 ^ __ROR4__(v70, 8);
  v94 = v71;
  HIDWORD(v71) = v71;
  v95 = (v71 >> 16) + v46;
  LODWORD(v71) = v95 ^ __ROR4__(v92, 7);
  v96 = v71;
  HIDWORD(v71) = v71;
  v97 = v93 + *a2 + (v71 >> 12);
  HIDWORD(v71) = v77;
  LODWORD(v71) = v77;
  v98 = v68 + v508 + (v71 >> 7);
  LODWORD(v71) = v98 ^ __ROR4__(v45, 8);
  v99 = v71;
  HIDWORD(v71) = v71;
  v100 = (v71 >> 16) + v55;
  v506 = v56;
  LODWORD(v71) = v100 ^ __ROR4__(v77, 7);
  v101 = v71;
  HIDWORD(v71) = v71;
  v102 = v98 + v56 + (v71 >> 12);
  LODWORD(v71) = __ROR4__(v94, 16);
  v103 = v97 ^ v71;
  v105 = __PAIR64__(v97 ^ (unsigned int)v71, __ROR4__(v99, 16));
  v104 = v102 ^ v105;
  LODWORD(v105) = v103;
  v106 = v105 >> 8;
  HIDWORD(v105) = v104;
  LODWORD(v105) = v104;
  v107 = v106 + v95;
  v108 = (v105 >> 8) + v100;
  LODWORD(v105) = v91 ^ __ROR4__(v88, 12);
  v109 = v105;
  HIDWORD(v105) = v105;
  v110 = v81 + v501 + (v105 >> 7);
  v111 = v107 ^ __ROR4__(v96, 12);
  LODWORD(v105) = v110 ^ __ROR4__(v104, 8);
  v112 = v105;
  HIDWORD(v105) = v105;
  v113 = (v105 >> 16) + v107;
  LODWORD(v105) = v113 ^ __ROR4__(v109, 7);
  v114 = v105;
  HIDWORD(v105) = v105;
  v115 = v110 + v492 + (v105 >> 12);
  LODWORD(v105) = v115 ^ __ROR4__(v112, 16);
  v116 = v105;
  HIDWORD(v105) = v105;
  v117 = (v105 >> 8) + v113;
  v502 = v57;
  HIDWORD(v105) = v111;
  LODWORD(v105) = v111;
  v118 = v89 + v57 + (v105 >> 7);
  v119 = v108 ^ __ROR4__(v101, 12);
  LODWORD(v105) = v118 ^ __ROR4__(v82, 8);
  v120 = v105;
  HIDWORD(v105) = v105;
  v121 = (v105 >> 16) + v108;
  LODWORD(v105) = v121 ^ __ROR4__(v111, 7);
  v122 = v105;
  HIDWORD(v105) = v105;
  v123 = v118 + v496 + (v105 >> 12);
  LODWORD(v105) = v123 ^ __ROR4__(v120, 16);
  v124 = v105;
  HIDWORD(v105) = v105;
  v125 = (v105 >> 8) + v121;
  HIDWORD(v105) = v119;
  LODWORD(v105) = v119;
  v126 = v97 + v498 + (v105 >> 7);
  v127 = v83 ^ __ROR4__(v80, 12);
  LODWORD(v105) = v126 ^ __ROR4__(v90, 8);
  v128 = v105;
  HIDWORD(v105) = v105;
  v129 = (v105 >> 16) + v83;
  LODWORD(v105) = v129 ^ __ROR4__(v119, 7);
  v130 = v105;
  HIDWORD(v105) = v105;
  v131 = v126 + v500 + (v105 >> 12);
  HIDWORD(v105) = v127;
  LODWORD(v105) = v127;
  v132 = v102 + v494 + (v105 >> 7);
  LODWORD(v105) = v132 ^ __ROR4__(v103, 8);
  v133 = v105;
  HIDWORD(v105) = v105;
  v134 = (v105 >> 16) + v91;
  LODWORD(v105) = v134 ^ __ROR4__(v127, 7);
  v135 = v105;
  HIDWORD(v105) = v105;
  v136 = v132 + v497 + (v105 >> 12);
  LODWORD(v105) = __ROR4__(v128, 16);
  v137 = v131 ^ v105;
  v139 = __PAIR64__(v131 ^ (unsigned int)v105, __ROR4__(v133, 16));
  v138 = v136 ^ v139;
  LODWORD(v139) = v137;
  v140 = v139 >> 8;
  HIDWORD(v139) = v138;
  LODWORD(v139) = v138;
  v141 = v140 + v129;
  v142 = (v139 >> 8) + v134;
  LODWORD(v139) = v142 ^ __ROR4__(v135, 12);
  v143 = v139;
  HIDWORD(v139) = v139;
  v144 = v115 + v507 + (v139 >> 7);
  v145 = v141 ^ __ROR4__(v130, 12);
  LODWORD(v139) = v144 ^ __ROR4__(v124, 8);
  v146 = v139;
  HIDWORD(v139) = v139;
  v147 = (v139 >> 16) + v141;
  LODWORD(v139) = v147 ^ __ROR4__(v143, 7);
  v148 = v139;
  HIDWORD(v139) = v139;
  v149 = v144 + v508 + (v139 >> 12);
  LODWORD(v139) = v149 ^ __ROR4__(v146, 16);
  v150 = v139;
  HIDWORD(v139) = v139;
  v151 = (v139 >> 8) + v147;
  LODWORD(v139) = v117 ^ __ROR4__(v114, 12);
  v152 = v139;
  HIDWORD(v139) = v139;
  v495 = a2[10];
  v153 = v123 + v495 + (v139 >> 7);
  LODWORD(v139) = v153 ^ __ROR4__(v137, 8);
  v154 = v139;
  HIDWORD(v139) = v139;
  v155 = (v139 >> 16) + v142;
  LODWORD(v139) = v155 ^ __ROR4__(v152, 7);
  v156 = v139;
  HIDWORD(v139) = v139;
  v157 = v153 + v57 + (v139 >> 12);
  LODWORD(v139) = v157 ^ __ROR4__(v154, 16);
  v158 = v139;
  HIDWORD(v139) = v139;
  v159 = (v139 >> 8) + v155;
  LODWORD(v139) = v125 ^ __ROR4__(v122, 12);
  v160 = v139;
  HIDWORD(v139) = v139;
  v161 = v131 + v56 + (v139 >> 7);
  LODWORD(v139) = v161 ^ __ROR4__(v138, 8);
  v162 = v139;
  HIDWORD(v139) = v139;
  v163 = (v139 >> 16) + v117;
  LODWORD(v139) = v163 ^ __ROR4__(v160, 7);
  v164 = v139;
  HIDWORD(v139) = v139;
  v165 = v161 + v499 + (v139 >> 12);
  HIDWORD(v139) = v145;
  LODWORD(v139) = v145;
  v166 = v136 + v503 + (v139 >> 7);
  LODWORD(v139) = v166 ^ __ROR4__(v116, 8);
  v167 = v139;
  HIDWORD(v139) = v139;
  v168 = (v139 >> 16) + v125;
  LODWORD(v139) = v168 ^ __ROR4__(v145, 7);
  v169 = v139;
  HIDWORD(v139) = v139;
  v170 = v166 + v500 + (v139 >> 12);
  LODWORD(v139) = __ROR4__(v162, 16);
  v171 = v165 ^ v139;
  v173 = __PAIR64__(v165 ^ (unsigned int)v139, __ROR4__(v167, 16));
  v172 = v170 ^ v173;
  LODWORD(v173) = v171;
  v174 = v173 >> 8;
  HIDWORD(v173) = v172;
  LODWORD(v173) = v172;
  v175 = v174 + v163;
  v176 = (v173 >> 8) + v168;
  LODWORD(v173) = v159 ^ __ROR4__(v156, 12);
  v177 = v173;
  HIDWORD(v173) = v173;
  v178 = v149 + v505 + (v173 >> 7);
  v179 = v175 ^ __ROR4__(v164, 12);
  LODWORD(v173) = v178 ^ __ROR4__(v172, 8);
  v180 = v173;
  HIDWORD(v173) = v173;
  v181 = (v173 >> 16) + v175;
  LODWORD(v173) = v181 ^ __ROR4__(v177, 7);
  v182 = v173;
  HIDWORD(v173) = v173;
  v183 = v178 + v496 + (v173 >> 12);
  LODWORD(v173) = v183 ^ __ROR4__(v180, 16);
  v184 = v173;
  HIDWORD(v173) = v173;
  v185 = (v173 >> 8) + v181;
  HIDWORD(v173) = v179;
  LODWORD(v173) = v179;
  v186 = v157 + v498 + (v173 >> 7);
  v187 = v176 ^ __ROR4__(v169, 12);
  LODWORD(v173) = v186 ^ __ROR4__(v150, 8);
  v188 = v173;
  HIDWORD(v173) = v173;
  v189 = (v173 >> 16) + v176;
  LODWORD(v173) = v189 ^ __ROR4__(v179, 7);
  v190 = v173;
  HIDWORD(v173) = v173;
  v191 = v186 + *a2 + (v173 >> 12);
  LODWORD(v173) = v191 ^ __ROR4__(v188, 16);
  v192 = v173;
  HIDWORD(v173) = v173;
  v193 = (v173 >> 8) + v189;
  HIDWORD(v173) = v187;
  LODWORD(v173) = v187;
  v194 = v165 + v492 + (v173 >> 7);
  v195 = v151 ^ __ROR4__(v148, 12);
  LODWORD(v173) = v194 ^ __ROR4__(v158, 8);
  v196 = v173;
  HIDWORD(v173) = v173;
  v197 = (v173 >> 16) + v151;
  LODWORD(v173) = v197 ^ __ROR4__(v187, 7);
  v198 = v173;
  HIDWORD(v173) = v173;
  v199 = v194 + v494 + (v173 >> 12);
  HIDWORD(v173) = v195;
  LODWORD(v173) = v195;
  v200 = v170 + v497 + (v173 >> 7);
  LODWORD(v173) = v200 ^ __ROR4__(v171, 8);
  v201 = v173;
  HIDWORD(v173) = v173;
  v202 = (v173 >> 16) + v159;
  LODWORD(v173) = v202 ^ __ROR4__(v195, 7);
  v203 = v173;
  HIDWORD(v173) = v173;
  v204 = v200 + v501 + (v173 >> 12);
  LODWORD(v173) = __ROR4__(v196, 16);
  v205 = v199 ^ v173;
  v207 = __PAIR64__(v199 ^ (unsigned int)v173, __ROR4__(v201, 16));
  v206 = v204 ^ v207;
  LODWORD(v207) = v205;
  v208 = v207 >> 8;
  HIDWORD(v207) = v206;
  LODWORD(v207) = v206;
  v209 = v208 + v197;
  v210 = (v207 >> 8) + v202;
  LODWORD(v207) = v210 ^ __ROR4__(v203, 12);
  v211 = v207;
  HIDWORD(v207) = v207;
  v212 = v183 + v495 + (v207 >> 7);
  v213 = v209 ^ __ROR4__(v198, 12);
  LODWORD(v207) = v212 ^ __ROR4__(v192, 8);
  v214 = v207;
  HIDWORD(v207) = v207;
  v215 = (v207 >> 16) + v209;
  LODWORD(v207) = v215 ^ __ROR4__(v211, 7);
  v216 = v207;
  HIDWORD(v207) = v207;
  v217 = v212 + v503 + (v207 >> 12);
  LODWORD(v207) = v217 ^ __ROR4__(v214, 16);
  v218 = v207;
  HIDWORD(v207) = v207;
  v219 = (v207 >> 8) + v215;
  LODWORD(v207) = v185 ^ __ROR4__(v182, 12);
  v220 = v207;
  HIDWORD(v207) = v207;
  v221 = v191 + v57 + (v207 >> 7);
  LODWORD(v207) = v221 ^ __ROR4__(v205, 8);
  v222 = v207;
  HIDWORD(v207) = v207;
  v223 = (v207 >> 16) + v210;
  LODWORD(v207) = v223 ^ __ROR4__(v220, 7);
  v224 = v207;
  HIDWORD(v207) = v207;
  v225 = v221 + v498 + (v207 >> 12);
  LODWORD(v207) = v225 ^ __ROR4__(v222, 16);
  v226 = v207;
  HIDWORD(v207) = v207;
  v227 = (v207 >> 8) + v223;
  LODWORD(v207) = v193 ^ __ROR4__(v190, 12);
  v228 = v207;
  HIDWORD(v207) = v207;
  v229 = v199 + v500 + (v207 >> 7);
  LODWORD(v207) = v229 ^ __ROR4__(v206, 8);
  v230 = v207;
  HIDWORD(v207) = v207;
  v231 = (v207 >> 16) + v185;
  LODWORD(v207) = v231 ^ __ROR4__(v228, 7);
  v232 = v207;
  HIDWORD(v207) = v207;
  v233 = v229 + v507 + (v207 >> 12);
  HIDWORD(v207) = v213;
  LODWORD(v207) = v213;
  v234 = v204 + v56 + (v207 >> 7);
  LODWORD(v207) = v234 ^ __ROR4__(v184, 8);
  v235 = v207;
  HIDWORD(v207) = v207;
  v236 = (v207 >> 16) + v193;
  LODWORD(v207) = v236 ^ __ROR4__(v213, 7);
  v237 = v207;
  HIDWORD(v207) = v207;
  v238 = v234 + v494 + (v207 >> 12);
  LODWORD(v207) = __ROR4__(v230, 16);
  v239 = v233 ^ v207;
  v241 = __PAIR64__(v233 ^ (unsigned int)v207, __ROR4__(v235, 16));
  v240 = v238 ^ v241;
  LODWORD(v241) = v239;
  v242 = v241 >> 8;
  HIDWORD(v241) = v240;
  LODWORD(v241) = v240;
  v243 = v242 + v231;
  v244 = (v241 >> 8) + v236;
  LODWORD(v241) = v227 ^ __ROR4__(v224, 12);
  v245 = v241;
  HIDWORD(v241) = v241;
  v246 = v217 + v508 + (v241 >> 7);
  v247 = v243 ^ __ROR4__(v232, 12);
  LODWORD(v241) = v246 ^ __ROR4__(v240, 8);
  v248 = v241;
  HIDWORD(v241) = v241;
  v249 = (v241 >> 16) + v243;
  LODWORD(v241) = v249 ^ __ROR4__(v245, 7);
  v250 = v241;
  HIDWORD(v241) = v241;
  v251 = v246 + *a2 + (v241 >> 12);
  LODWORD(v241) = v251 ^ __ROR4__(v248, 16);
  v252 = v241;
  HIDWORD(v241) = v241;
  v253 = (v241 >> 8) + v249;
  HIDWORD(v241) = v247;
  LODWORD(v241) = v247;
  v254 = v225 + v492 + (v241 >> 7);
  v255 = v244 ^ __ROR4__(v237, 12);
  LODWORD(v241) = v254 ^ __ROR4__(v218, 8);
  v256 = v241;
  HIDWORD(v241) = v241;
  v257 = (v241 >> 16) + v244;
  LODWORD(v241) = v257 ^ __ROR4__(v247, 7);
  v258 = v241;
  HIDWORD(v241) = v241;
  v259 = v254 + v499 + (v241 >> 12);
  LODWORD(v241) = v259 ^ __ROR4__(v256, 16);
  v260 = v241;
  HIDWORD(v241) = v241;
  v261 = (v241 >> 8) + v257;
  HIDWORD(v241) = v255;
  LODWORD(v241) = v255;
  v262 = v233 + v496 + (v241 >> 7);
  v263 = v219 ^ __ROR4__(v216, 12);
  LODWORD(v241) = v262 ^ __ROR4__(v226, 8);
  v264 = v241;
  HIDWORD(v241) = v241;
  v265 = (v241 >> 16) + v219;
  LODWORD(v241) = v265 ^ __ROR4__(v255, 7);
  v266 = v241;
  HIDWORD(v241) = v241;
  v267 = v262 + v497 + (v241 >> 12);
  HIDWORD(v241) = v263;
  LODWORD(v241) = v263;
  v268 = v238 + v501 + (v241 >> 7);
  LODWORD(v241) = v268 ^ __ROR4__(v239, 8);
  v269 = v241;
  HIDWORD(v241) = v241;
  v270 = (v241 >> 16) + v227;
  LODWORD(v241) = v270 ^ __ROR4__(v263, 7);
  v271 = v241;
  HIDWORD(v241) = v241;
  v272 = v268 + v505 + (v241 >> 12);
  LODWORD(v241) = __ROR4__(v264, 16);
  v273 = v267 ^ v241;
  v275 = __PAIR64__(v267 ^ (unsigned int)v241, __ROR4__(v269, 16));
  v274 = v272 ^ v275;
  LODWORD(v275) = v273;
  v276 = v275 >> 8;
  HIDWORD(v275) = v274;
  LODWORD(v275) = v274;
  v277 = v276 + v265;
  v278 = (v275 >> 8) + v270;
  LODWORD(v275) = v278 ^ __ROR4__(v271, 12);
  v279 = v275;
  HIDWORD(v275) = v275;
  v280 = v251 + v57 + (v275 >> 7);
  v281 = v277 ^ __ROR4__(v266, 12);
  LODWORD(v275) = v280 ^ __ROR4__(v260, 8);
  v282 = v275;
  HIDWORD(v275) = v275;
  v283 = (v275 >> 16) + v277;
  LODWORD(v275) = v283 ^ __ROR4__(v279, 7);
  v284 = v275;
  HIDWORD(v275) = v275;
  v285 = v280 + v56 + (v275 >> 12);
  LODWORD(v275) = v285 ^ __ROR4__(v282, 16);
  v286 = v275;
  HIDWORD(v275) = v275;
  v287 = (v275 >> 8) + v283;
  LODWORD(v275) = v253 ^ __ROR4__(v250, 12);
  v288 = v275;
  HIDWORD(v275) = v275;
  v289 = v259 + v498 + (v275 >> 7);
  LODWORD(v275) = v289 ^ __ROR4__(v273, 8);
  v290 = v275;
  HIDWORD(v275) = v275;
  v291 = (v275 >> 16) + v278;
  LODWORD(v275) = v291 ^ __ROR4__(v288, 7);
  v292 = v275;
  HIDWORD(v275) = v275;
  v293 = v289 + v492 + (v275 >> 12);
  LODWORD(v275) = v293 ^ __ROR4__(v290, 16);
  v294 = v275;
  HIDWORD(v275) = v275;
  v295 = (v275 >> 8) + v291;
  LODWORD(v275) = v261 ^ __ROR4__(v258, 12);
  v296 = v275;
  HIDWORD(v275) = v275;
  v297 = v267 + v494 + (v275 >> 7);
  LODWORD(v275) = v297 ^ __ROR4__(v274, 8);
  v298 = v275;
  HIDWORD(v275) = v275;
  v299 = (v275 >> 16) + v253;
  LODWORD(v275) = v299 ^ __ROR4__(v296, 7);
  v300 = v275;
  HIDWORD(v275) = v275;
  v301 = v297 + v495 + (v275 >> 12);
  HIDWORD(v275) = v281;
  LODWORD(v275) = v281;
  v302 = v272 + v500 + (v275 >> 7);
  LODWORD(v275) = v302 ^ __ROR4__(v252, 8);
  v303 = v275;
  HIDWORD(v275) = v275;
  v304 = (v275 >> 16) + v261;
  LODWORD(v275) = v304 ^ __ROR4__(v281, 7);
  v305 = v275;
  HIDWORD(v275) = v275;
  v306 = v302 + v497 + (v275 >> 12);
  LODWORD(v275) = __ROR4__(v298, 16);
  v307 = v301 ^ v275;
  v309 = __PAIR64__(v301 ^ (unsigned int)v275, __ROR4__(v303, 16));
  v308 = v306 ^ v309;
  LODWORD(v309) = v307;
  v310 = v309 >> 8;
  HIDWORD(v309) = v308;
  LODWORD(v309) = v308;
  v311 = v310 + v299;
  v312 = (v309 >> 8) + v304;
  LODWORD(v309) = v295 ^ __ROR4__(v292, 12);
  v313 = v309;
  HIDWORD(v309) = v309;
  v314 = v285 + v503 + (v309 >> 7);
  v315 = v311 ^ __ROR4__(v300, 12);
  LODWORD(v309) = v314 ^ __ROR4__(v308, 8);
  v316 = v309;
  HIDWORD(v309) = v309;
  v317 = (v309 >> 16) + v311;
  LODWORD(v309) = v317 ^ __ROR4__(v313, 7);
  v318 = v309;
  HIDWORD(v309) = v309;
  v319 = v314 + v499 + (v309 >> 12);
  LODWORD(v309) = v319 ^ __ROR4__(v316, 16);
  v320 = v309;
  HIDWORD(v309) = v309;
  v321 = (v309 >> 8) + v317;
  HIDWORD(v309) = v315;
  LODWORD(v309) = v315;
  v322 = v293 + v496 + (v309 >> 7);
  v323 = v312 ^ __ROR4__(v305, 12);
  LODWORD(v309) = v322 ^ __ROR4__(v286, 8);
  v324 = v309;
  HIDWORD(v309) = v309;
  v325 = (v309 >> 16) + v312;
  LODWORD(v309) = v325 ^ __ROR4__(v315, 7);
  v326 = v309;
  HIDWORD(v309) = v309;
  v327 = v322 + v507 + (v309 >> 12);
  LODWORD(v309) = v327 ^ __ROR4__(v324, 16);
  v328 = v309;
  HIDWORD(v309) = v309;
  v329 = (v309 >> 8) + v325;
  HIDWORD(v309) = v323;
  LODWORD(v309) = v323;
  v330 = v301 + *a2 + (v309 >> 7);
  v331 = v287 ^ __ROR4__(v284, 12);
  LODWORD(v309) = v330 ^ __ROR4__(v294, 8);
  v332 = v309;
  HIDWORD(v309) = v309;
  v333 = (v309 >> 16) + v287;
  LODWORD(v309) = v333 ^ __ROR4__(v323, 7);
  v334 = v309;
  HIDWORD(v309) = v309;
  v335 = v330 + v501 + (v309 >> 12);
  HIDWORD(v309) = v331;
  LODWORD(v309) = v331;
  v336 = v306 + v505 + (v309 >> 7);
  LODWORD(v309) = v336 ^ __ROR4__(v307, 8);
  v337 = v309;
  HIDWORD(v309) = v309;
  v338 = (v309 >> 16) + v295;
  LODWORD(v309) = v338 ^ __ROR4__(v331, 7);
  v339 = v309;
  HIDWORD(v309) = v309;
  v340 = v336 + v508 + (v309 >> 12);
  LODWORD(v309) = __ROR4__(v332, 16);
  v341 = v335 ^ v309;
  v343 = __PAIR64__(v335 ^ (unsigned int)v309, __ROR4__(v337, 16));
  v342 = v340 ^ v343;
  LODWORD(v343) = v341;
  v344 = v343 >> 8;
  HIDWORD(v343) = v342;
  LODWORD(v343) = v342;
  v345 = v344 + v333;
  v346 = (v343 >> 8) + v338;
  LODWORD(v343) = v346 ^ __ROR4__(v339, 12);
  v347 = v343;
  HIDWORD(v343) = v343;
  v348 = v319 + v498 + (v343 >> 7);
  v349 = v345 ^ __ROR4__(v334, 12);
  LODWORD(v343) = v348 ^ __ROR4__(v328, 8);
  v350 = v343;
  HIDWORD(v343) = v343;
  v351 = (v343 >> 16) + v345;
  LODWORD(v343) = v351 ^ __ROR4__(v347, 7);
  v352 = v343;
  HIDWORD(v343) = v343;
  v353 = v348 + v500 + (v343 >> 12);
  LODWORD(v343) = v353 ^ __ROR4__(v350, 16);
  v354 = v343;
  HIDWORD(v343) = v343;
  v355 = (v343 >> 8) + v351;
  LODWORD(v343) = v321 ^ __ROR4__(v318, 12);
  v356 = v343;
  HIDWORD(v343) = v343;
  v357 = v327 + v492 + (v343 >> 7);
  LODWORD(v343) = v357 ^ __ROR4__(v341, 8);
  v358 = v343;
  HIDWORD(v343) = v343;
  v359 = (v343 >> 16) + v346;
  LODWORD(v343) = v359 ^ __ROR4__(v356, 7);
  v360 = v343;
  HIDWORD(v343) = v343;
  v361 = v357 + v496 + (v343 >> 12);
  LODWORD(v343) = v361 ^ __ROR4__(v358, 16);
  v362 = v343;
  HIDWORD(v343) = v343;
  v363 = (v343 >> 8) + v359;
  LODWORD(v343) = v329 ^ __ROR4__(v326, 12);
  v364 = v343;
  HIDWORD(v343) = v343;
  v365 = v335 + v497 + (v343 >> 7);
  LODWORD(v343) = v365 ^ __ROR4__(v342, 8);
  v366 = v343;
  HIDWORD(v343) = v343;
  v367 = (v343 >> 16) + v321;
  LODWORD(v343) = v367 ^ __ROR4__(v364, 7);
  v368 = v343;
  HIDWORD(v343) = v343;
  v369 = v365 + v57 + (v343 >> 12);
  HIDWORD(v343) = v349;
  LODWORD(v343) = v349;
  v370 = v340 + v494 + (v343 >> 7);
  LODWORD(v343) = v370 ^ __ROR4__(v320, 8);
  v371 = v343;
  HIDWORD(v343) = v343;
  v372 = (v343 >> 16) + v329;
  LODWORD(v343) = v372 ^ __ROR4__(v349, 7);
  v373 = v343;
  HIDWORD(v343) = v343;
  v374 = v370 + v501 + (v343 >> 12);
  LODWORD(v343) = __ROR4__(v366, 16);
  v375 = v369 ^ v343;
  v377 = __PAIR64__(v369 ^ (unsigned int)v343, __ROR4__(v371, 16));
  v376 = v374 ^ v377;
  LODWORD(v377) = v375;
  v378 = v377 >> 8;
  HIDWORD(v377) = v376;
  LODWORD(v377) = v376;
  v379 = v378 + v367;
  v380 = (v377 >> 8) + v372;
  LODWORD(v377) = v363 ^ __ROR4__(v360, 12);
  v381 = v377;
  HIDWORD(v377) = v377;
  v382 = v353 + v56 + (v377 >> 7);
  v383 = v379 ^ __ROR4__(v368, 12);
  LODWORD(v377) = v382 ^ __ROR4__(v376, 8);
  v384 = v377;
  HIDWORD(v377) = v377;
  v385 = (v377 >> 16) + v379;
  LODWORD(v377) = v385 ^ __ROR4__(v381, 7);
  v386 = v377;
  HIDWORD(v377) = v377;
  v387 = v382 + v507 + (v377 >> 12);
  LODWORD(v377) = v387 ^ __ROR4__(v384, 16);
  v388 = v377;
  HIDWORD(v377) = v377;
  v389 = (v377 >> 8) + v385;
  HIDWORD(v377) = v383;
  LODWORD(v377) = v383;
  v390 = v361 + *a2 + (v377 >> 7);
  v391 = v380 ^ __ROR4__(v373, 12);
  LODWORD(v377) = v390 ^ __ROR4__(v354, 8);
  v392 = v377;
  HIDWORD(v377) = v377;
  v393 = (v377 >> 16) + v380;
  LODWORD(v377) = v393 ^ __ROR4__(v383, 7);
  v394 = v377;
  HIDWORD(v377) = v377;
  v395 = v390 + v495 + (v377 >> 12);
  LODWORD(v377) = v395 ^ __ROR4__(v392, 16);
  v396 = v377;
  HIDWORD(v377) = v377;
  v397 = (v377 >> 8) + v393;
  HIDWORD(v377) = v391;
  LODWORD(v377) = v391;
  v398 = v369 + v499 + (v377 >> 7);
  v399 = v355 ^ __ROR4__(v352, 12);
  LODWORD(v377) = v398 ^ __ROR4__(v362, 8);
  v400 = v377;
  HIDWORD(v377) = v377;
  v401 = (v377 >> 16) + v355;
  LODWORD(v377) = v401 ^ __ROR4__(v391, 7);
  v402 = v377;
  HIDWORD(v377) = v377;
  v403 = v398 + v505 + (v377 >> 12);
  HIDWORD(v377) = v399;
  LODWORD(v377) = v399;
  v404 = v374 + v508 + (v377 >> 7);
  LODWORD(v377) = v404 ^ __ROR4__(v375, 8);
  v405 = v377;
  HIDWORD(v377) = v377;
  v406 = (v377 >> 16) + v363;
  LODWORD(v377) = v406 ^ __ROR4__(v399, 7);
  v407 = v377;
  HIDWORD(v377) = v377;
  v408 = v404 + v503 + (v377 >> 12);
  LODWORD(v377) = __ROR4__(v400, 16);
  v409 = v403 ^ v377;
  v411 = __PAIR64__(v403 ^ (unsigned int)v377, __ROR4__(v405, 16));
  v410 = v408 ^ v411;
  LODWORD(v411) = v409;
  v412 = v411 >> 8;
  HIDWORD(v411) = v410;
  LODWORD(v411) = v410;
  v413 = v412 + v401;
  v414 = (v411 >> 8) + v406;
  LODWORD(v411) = v414 ^ __ROR4__(v407, 12);
  v415 = v411;
  HIDWORD(v411) = v411;
  v416 = v387 + v492 + (v411 >> 7);
  v417 = v413 ^ __ROR4__(v402, 12);
  LODWORD(v411) = v416 ^ __ROR4__(v396, 8);
  v418 = v411;
  HIDWORD(v411) = v411;
  v419 = (v411 >> 16) + v413;
  LODWORD(v411) = v419 ^ __ROR4__(v415, 7);
  v420 = v411;
  HIDWORD(v411) = v411;
  v421 = v416 + v494 + (v411 >> 12);
  LODWORD(v411) = v421 ^ __ROR4__(v418, 16);
  v422 = v411;
  HIDWORD(v411) = v411;
  v423 = (v411 >> 8) + v419;
  LODWORD(v411) = v389 ^ __ROR4__(v386, 12);
  v424 = v411;
  HIDWORD(v411) = v411;
  v425 = v395 + v496 + (v411 >> 7);
  LODWORD(v411) = v425 ^ __ROR4__(v409, 8);
  v426 = v411;
  HIDWORD(v411) = v411;
  v427 = (v411 >> 16) + v414;
  v428 = v397 ^ __ROR4__(v394, 12);
  LODWORD(v411) = v427 ^ __ROR4__(v424, 7);
  v429 = v411;
  HIDWORD(v411) = v411;
  v430 = v425 + v504 + (v411 >> 12);
  LODWORD(v411) = v430 ^ __ROR4__(v426, 16);
  v431 = v411;
  HIDWORD(v411) = v411;
  v432 = (v411 >> 8) + v427;
  HIDWORD(v411) = v428;
  LODWORD(v411) = v428;
  v433 = v403 + v501 + (v411 >> 7);
  LODWORD(v411) = v433 ^ __ROR4__(v410, 8);
  v434 = v411;
  HIDWORD(v411) = v411;
  v435 = (v411 >> 16) + v389;
  LODWORD(v411) = v435 ^ __ROR4__(v428, 7);
  v436 = v411;
  HIDWORD(v411) = v411;
  v437 = v433 + v498 + (v411 >> 12);
  HIDWORD(v411) = v417;
  LODWORD(v411) = v417;
  v438 = v408 + v497 + (v411 >> 7);
  LODWORD(v411) = v438 ^ __ROR4__(v388, 8);
  v439 = v411;
  HIDWORD(v411) = v411;
  v441 = (v411 >> 16) + v397;
  LODWORD(v411) = v437 ^ __ROR4__(v434, 16);
  v440 = v411;
  HIDWORD(v411) = v411;
  v442 = v411 >> 8;
  LODWORD(v411) = v441 ^ __ROR4__(v417, 7);
  v443 = v411;
  HIDWORD(v411) = v411;
  v444 = v438 + v505 + (v411 >> 12);
  LODWORD(v411) = v444 ^ __ROR4__(v439, 16);
  v445 = v411;
  HIDWORD(v411) = v411;
  v446 = v442 + v435;
  v447 = (v411 >> 8) + v441;
  LODWORD(v411) = v432 ^ __ROR4__(v429, 12);
  v448 = v411;
  HIDWORD(v411) = v411;
  v449 = v446 ^ __ROR4__(v436, 12);
  v450 = v421 + v500 + (v411 >> 7);
  LODWORD(v411) = v450 ^ __ROR4__(v445, 8);
  v451 = v411;
  HIDWORD(v411) = v411;
  v452 = (v411 >> 16) + v446;
  LODWORD(v411) = v452 ^ __ROR4__(v448, 7);
  v453 = v411;
  HIDWORD(v411) = v411;
  v454 = v450 + v495 + (v411 >> 12);
  LODWORD(v411) = v454 ^ __ROR4__(v451, 16);
  v455 = v411;
  HIDWORD(v411) = v411;
  v456 = (v411 >> 8) + v452;
  HIDWORD(v411) = v449;
  LODWORD(v411) = v449;
  v457 = v447 ^ __ROR4__(v443, 12);
  v458 = v430 + v499 + (v411 >> 7);
  LODWORD(v411) = v458 ^ __ROR4__(v422, 8);
  v459 = v411;
  HIDWORD(v411) = v411;
  v460 = (v411 >> 16) + v447;
  LODWORD(v411) = v460 ^ __ROR4__(v449, 7);
  v461 = v411;
  HIDWORD(v411) = v411;
  v462 = v458 + v502 + (v411 >> 12);
  LODWORD(v411) = v462 ^ __ROR4__(v459, 16);
  v463 = v411;
  HIDWORD(v411) = v411;
  v464 = (v411 >> 8) + v460;
  HIDWORD(v411) = v457;
  LODWORD(v411) = v457;
  v465 = v423 ^ __ROR4__(v420, 12);
  v466 = v437 + v507 + (v411 >> 7);
  LODWORD(v411) = v466 ^ __ROR4__(v431, 8);
  v467 = v411;
  HIDWORD(v411) = v411;
  v468 = (v411 >> 16) + v423;
  LODWORD(v411) = v468 ^ __ROR4__(v457, 7);
  v469 = v411;
  HIDWORD(v411) = v411;
  v470 = v466 + v508 + (v411 >> 12);
  HIDWORD(v411) = v465;
  LODWORD(v411) = v465;
  v471 = v444 + v503 + (v411 >> 7);
  LODWORD(v411) = v471 ^ __ROR4__(v440, 8);
  v472 = v411;
  HIDWORD(v411) = v411;
  v474 = (v411 >> 16) + v432;
  LODWORD(v411) = v470 ^ __ROR4__(v467, 16);
  v473 = v411;
  HIDWORD(v411) = v411;
  v475 = v411 >> 8;
  LODWORD(v411) = v474 ^ __ROR4__(v465, 7);
  v476 = v411;
  HIDWORD(v411) = v411;
  v478 = v471 + v506 + (v411 >> 12);
  LODWORD(v411) = v478 ^ __ROR4__(v472, 16);
  v479 = v411;
  HIDWORD(v411) = v411;
  v480 = v475 + v468;
  v481 = (v411 >> 8) + v474;
  v482 = v480 ^ __ROR4__(v469, 12);
  *a1 = v480 ^ v454;
  a1[1] = v481 ^ v462;
  LODWORD(v411) = __ROR4__(v453, 12);
  v483 = v456 ^ v411;
  v485 = __PAIR64__(v456 ^ (unsigned int)v411, __ROR4__(v461, 12));
  v484 = v464 ^ v485;
  a1[2] = v456 ^ v470;
  a1[3] = v464 ^ v478;
  LODWORD(v485) = v483;
  v486 = v485 >> 7;
  HIDWORD(v485) = v481 ^ __ROR4__(v476, 12);
  LODWORD(v485) = HIDWORD(v485);
  v487 = (v485 >> 7) ^ __ROR4__(v463, 8);
  v488 = __PAIR64__(v484, __ROR4__(v473, 8));
  a1[4] = v487;
  a1[5] = v486 ^ v488;
  LODWORD(v488) = v484;
  v489 = v488 >> 7;
  v491 = __PAIR64__(v482, __ROR4__(v479, 8));
  v490 = v489 ^ v491;
  LODWORD(v491) = v482;
  a1[6] = v490;
  a1[7] = (v491 >> 7) ^ __ROR4__(v455, 8);
  return v506;
}
