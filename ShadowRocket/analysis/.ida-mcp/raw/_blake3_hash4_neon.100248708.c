// _blake3_hash4_neon @ 0x100248708
int64x2_t __fastcall blake3_hash4_neon(
        _QWORD *a1,
        __int64 a2,
        const float *a3,
        unsigned __int64 a4,
        unsigned int a5,
        char a6,
        char a7,
        char a8,
        int64x2_t *a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int64 a17,
        __int64 a18,
        __int64 a19,
        __int64 a20,
        __int64 a21,
        __int64 a22,
        __int64 a23,
        __int64 a24,
        __int64 a25,
        __int64 a26,
        __int64 a27,
        __int64 a28,
        __int64 a29,
        __int64 a30,
        __int64 a31,
        __int64 a32,
        __int64 a33,
        __int64 a34,
        __int64 a35,
        __int64 a36,
        __int64 a37,
        __int64 a38,
        __int64 a39,
        __int64 a40,
        __int64 a41,
        __int64 a42,
        __int64 a43,
        __int64 a44,
        __int64 a45,
        __int64 a46,
        __int64 a47,
        __int64 a48,
        __int64 a49,
        __int64 a50,
        __int64 a51,
        __int64 a52,
        __int64 a53,
        __int64 a54,
        __int64 a55,
        __int64 a56,
        __int64 a57,
        __int64 a58,
        __int64 a59,
        __int64 a60,
        __int64 a61,
        __int64 a62,
        __int64 a63)
{
  const float *v63; // x8
  const float *v64; // x9
  const float *v65; // x10
  const float *v66; // x11
  int32x4_t v67; // q14
  const float *v68; // x12
  const float *v69; // x13
  int32x4_t v70; // q13
  int32x4_t v71; // q5
  int32x4_t v72; // q15
  int32x4_t v73; // q11
  int32x4_t v74; // q10
  const float *v75; // x9
  int32x4_t v76; // q7
  int32x4_t v77; // q16
  int32x2_t v78; // d0
  int64x2_t v79; // off
  int64x2_t v80; // q2
  int64x2_t v81; // q3
  int64x2_t v82; // q1
  char v83; // w13
  __int64 v84; // x9
  __int64 v85; // x10
  __int64 v86; // x11
  __int64 v87; // x12
  char v88; // w14
  int32x4_t v89; // q16
  int32x4_t v90; // q19
  int32x4_t v91; // q17
  int32x4_t v92; // q20
  int32x4_t v93; // q18
  int32x4_t v94; // q24
  int32x4_t v95; // q23
  int32x4_t v96; // q26
  int32x4_t v97; // q21
  int32x4_t v98; // q0
  int32x4_t v99; // q25
  int32x4_t v100; // q28
  int64x2_t v101; // q27
  int64x2_t v102; // q16
  int64x2_t v103; // q29
  int64x2_t v104; // q4
  int32x4_t v105; // q17
  int32x4_t v106; // q1
  int32x4_t v107; // q6
  int32x4_t v108; // q19
  int64x2_t v109; // q20
  int64x2_t v110; // q26
  int32x4_t v111; // q12
  int32x4_t v112; // q18
  int32x4_t v113; // q20
  int64x2_t v114; // q4
  int32x4_t v115; // q27
  int64x2_t v116; // q1
  int64x2_t v117; // q2
  int32x4_t v118; // q26
  int32x4_t v119; // q30
  int32x4_t v120; // q23
  int32x4_t v121; // q31
  int64x2_t v122; // q3
  int64x2_t v123; // q2
  int32x4_t v124; // q25
  int32x4_t v125; // q1
  int32x4_t v126; // q2
  int32x4_t v127; // q24
  int32x4_t v128; // q14
  int32x4_t v129; // q16
  int32x4_t v130; // q3
  int32x4_t v131; // q4
  int32x4_t v132; // q6
  int32x4_t v133; // q13
  int32x4_t v134; // q5
  int32x4_t v135; // q15
  int32x4_t v136; // q0
  int32x4_t v137; // q10
  int32x4_t v138; // q9
  int32x4_t v139; // q11
  int32x4_t v140; // q8
  int32x4_t v141; // q9
  int32x4_t v142; // q10
  int32x4_t v143; // q11
  int32x4_t v144; // q7
  int32x4_t v145; // q12
  int32x4_t v146; // q7
  int32x4_t v147; // q3
  int32x4_t v148; // q1
  int32x4_t v149; // q8
  int32x4_t v150; // q5
  int32x4_t v151; // q8
  int32x4_t v152; // q4
  int32x4_t v153; // q2
  int32x4_t v154; // q9
  int32x4_t v155; // q15
  int32x4_t v156; // q9
  int32x4_t v157; // q6
  int32x4_t v158; // q0
  int32x4_t v159; // q10
  int32x4_t v160; // q14
  int32x4_t v161; // q16
  int32x4_t v162; // q10
  int32x4_t v163; // q11
  int32x4_t v164; // q12
  int32x4_t v165; // q13
  int32x4_t v166; // q7
  int32x4_t v167; // q10
  int32x4_t v168; // q0
  int32x4_t v169; // q12
  int32x4_t v170; // q15
  int32x4_t v171; // q12
  int32x4_t v172; // q3
  int32x4_t v173; // q11
  int32x4_t v174; // q8
  int32x4_t v175; // q14
  int32x4_t v176; // q8
  int32x4_t v177; // q4
  int32x4_t v178; // q1
  int32x4_t v179; // q9
  int32x4_t v180; // q13
  int32x4_t v181; // q16
  int32x4_t v182; // q6
  int32x4_t v183; // q2
  int32x4_t v184; // q5
  int32x4_t v185; // q9
  int32x4_t v186; // q7
  int32x4_t v187; // q17
  int32x4_t v188; // q5
  int32x4_t v189; // q10
  int32x4_t v190; // q15
  int32x4_t v191; // q10
  int32x4_t v192; // q12
  int32x4_t v193; // q3
  int32x4_t v194; // q11
  int32x4_t v195; // q14
  int32x4_t v196; // q8
  int32x4_t v197; // q4
  int32x4_t v198; // q1
  int32x4_t v199; // q11
  int32x4_t v200; // q13
  int32x4_t v201; // q16
  int32x4_t v202; // q6
  int32x4_t v203; // q2
  int32x4_t v204; // q9
  int32x4_t v205; // q11
  int32x4_t v206; // q7
  int32x4_t v207; // q9
  int32x4_t v208; // q1
  int32x4_t v209; // q11
  int32x4_t v210; // q12
  int32x4_t v211; // q11
  int32x4_t v212; // q4
  int32x4_t v213; // q2
  int32x4_t v214; // q10
  int32x4_t v215; // q15
  int32x4_t v216; // q0
  int32x4_t v217; // q6
  int32x4_t v218; // q8
  int32x4_t v219; // q5
  int32x4_t v220; // q14
  int32x4_t v221; // q16
  int32x4_t v222; // q17
  int32x4_t v223; // q3
  int32x4_t v224; // q5
  int32x4_t v225; // q13
  int32x4_t v226; // q7
  int32x4_t v227; // q10
  int32x4_t v228; // q1
  int32x4_t v229; // q9
  int32x4_t v230; // q5
  int32x4_t v231; // q11
  int32x4_t v232; // q4
  int32x4_t v233; // q9
  int32x4_t v234; // q2
  int32x4_t v235; // q12
  int32x4_t v236; // q0
  int32x4_t v237; // q2
  int32x4_t v238; // q6
  int32x4_t v239; // q8
  int32x4_t v240; // q14
  int32x4_t v241; // q16
  int32x4_t v242; // q17
  int32x4_t v243; // q3
  int32x4_t v244; // q8
  int32x4_t v245; // q13
  int32x4_t v246; // q7
  int32x4_t v247; // q17
  int32x4_t v248; // q6
  int32x4_t v249; // q8
  int32x4_t v250; // q12
  int32x4_t v251; // q11
  int32x4_t v252; // q10
  int32x4_t v253; // q3
  int32x4_t v254; // q8
  int32x4_t v255; // q14
  int32x4_t v256; // q0
  int32x4_t v257; // q4
  int32x4_t v258; // q1
  int32x4_t v259; // q8
  int32x4_t v260; // q13
  int32x4_t v261; // q16
  int32x4_t v262; // q2
  int32x4_t v263; // q15
  int32x4_t v264; // q5
  int32x4_t v265; // q8
  int32x4_t v266; // q7
  int32x4_t v267; // q5
  int32x4_t v268; // q6
  int32x4_t v269; // q17
  int32x4_t v270; // q12
  int32x4_t v271; // q17
  int32x4_t v272; // q10
  int32x4_t v273; // q9
  int32x4_t v274; // q3
  int32x4_t v275; // q11
  int32x4_t v276; // q0
  int32x4_t v277; // q3
  int32x4_t v278; // q1
  int32x4_t v279; // q4
  int32x4_t v280; // q13
  int32x4_t v281; // q4
  int32x4_t v282; // q2
  int32x4_t v283; // q16
  int32x4_t v284; // q8
  int32x4_t v285; // q14
  int32x4_t v286; // q7
  int32x4_t v287; // q8
  int32x4_t v288; // q1
  int32x4_t v289; // q10
  int32x4_t v290; // q14
  int32x4_t v291; // q17
  int32x4_t v292; // q3
  int32x4_t v293; // q16
  int32x4_t v294; // q10
  int32x4_t v295; // q12
  int32x4_t v296; // q0
  int32x4_t v297; // q2
  int32x4_t v298; // q6
  int32x4_t v299; // q10
  int32x4_t v300; // q11
  int32x4_t v301; // q4
  int32x4_t v302; // q15
  int32x4_t v303; // q18
  int32x4_t v304; // q5
  int32x4_t v305; // q13
  int32x4_t v306; // q7
  int32x4_t v307; // q10
  int32x4_t v308; // q8
  int32x4_t v309; // q1
  int32x4_t v310; // q5
  int32x4_t v311; // q1
  int32x4_t v312; // q3
  int32x4_t v313; // q9
  int32x4_t v314; // q16
  int32x4_t v315; // q17
  int32x4_t v316; // q0
  int32x4_t v317; // q2
  int32x4_t v318; // q6
  int32x4_t v319; // q16
  int32x4_t v320; // q11
  int32x4_t v321; // q4
  int32x4_t v322; // q16
  int32x4_t v323; // q18
  int32x4_t v324; // q12
  int32x4_t v325; // q13
  int32x4_t v326; // q7
  int32x4_t v327; // q16
  int32x4_t v328; // q6
  int32x4_t v329; // q17
  int32x4_t v330; // q12
  int32x4_t v331; // q1
  int32x4_t v332; // q17
  int32x4_t v333; // q18
  int32x4_t v334; // q10
  int32x4_t v335; // q11
  int32x4_t v336; // q0
  int32x4_t v337; // q3
  int32x4_t v338; // q10
  int32x4_t v339; // q8
  int32x4_t v340; // q13
  int32x4_t v341; // q4
  int32x4_t v342; // q2
  int32x4_t v343; // q14
  int32x4_t v344; // q5
  int32x4_t v345; // q15
  int32x4_t v346; // q7
  int32x4_t v347; // q5
  int32x4_t v348; // q8
  int32x4_t v349; // q6
  int32x4_t v350; // q16
  int32x4_t v351; // q1
  int32x4_t v352; // q6
  int32x4_t v353; // q9
  int32x4_t v354; // q17
  int32x4_t v355; // q18
  int32x4_t v356; // q0
  int32x4_t v357; // q3
  int32x4_t v358; // q17
  int32x4_t v359; // q10
  int32x4_t v360; // q11
  int32x4_t v361; // q4
  int32x4_t v362; // q2
  int32x4_t v363; // q10
  int32x4_t v364; // q12
  int32x4_t v365; // q13
  int32x4_t v366; // q7
  int32x4_t v367; // q6
  int32x4_t v368; // q17
  int32x4_t v369; // q12
  int32x4_t v370; // q13
  int32x4_t v371; // q1
  int32x4_t v372; // q3
  int32x4_t v373; // q12
  int32x4_t v374; // q16
  int32x4_t v375; // q14
  int32x4_t v376; // q0
  int32x4_t v377; // q2
  int32x4_t v378; // q16
  int32x4_t v379; // q18
  int32x4_t v380; // q15
  int32x4_t v381; // q4
  int32x4_t v382; // q18
  int32x4_t v383; // q19
  int32x4_t v384; // q5
  int32x4_t v385; // q11
  int32x4_t v386; // q7
  int32x4_t v387; // q10
  int32x4_t v388; // q8
  int32x4_t v389; // q6
  int32x4_t v390; // q5
  int32x4_t v391; // q1
  int32x4_t v392; // q3
  int32x4_t v393; // q9
  int32x4_t v394; // q6
  int32x4_t v395; // q17
  int32x4_t v396; // q0
  int32x4_t v397; // q2
  int32x4_t v398; // q6
  int32x4_t v399; // q16
  int32x4_t v400; // q12
  int32x4_t v401; // q4
  int32x4_t v402; // q16
  int32x4_t v403; // q18
  int32x4_t v404; // q19
  int32x4_t v405; // q11
  int32x4_t v406; // q7
  int32x4_t v407; // q16
  int32x4_t v408; // q6
  int32x4_t v409; // q17
  int32x4_t v410; // q19
  int32x4_t v411; // q1
  int32x4_t v412; // q17
  int32x4_t v413; // q18
  int32x4_t v414; // q10
  int32x4_t v415; // q12
  int32x4_t v416; // q0
  int32x4_t v417; // q3
  int32x4_t v418; // q10
  int32x4_t v419; // q8
  int32x4_t v420; // q11
  int32x4_t v421; // q4
  int32x4_t v422; // q2
  int32x4_t v423; // q13
  int32x4_t v424; // q5
  int32x4_t v425; // q14
  int32x4_t v426; // q7
  int32x4_t v427; // q5
  int32x4_t v428; // q8
  int32x4_t v429; // q6
  int32x4_t v430; // q16
  int32x4_t v431; // q1
  int32x4_t v432; // q6
  int32x4_t v433; // q9
  int32x4_t v434; // q17
  int32x4_t v435; // q18
  int32x4_t v436; // q0
  int32x4_t v437; // q3
  int32x4_t v438; // q17
  int32x4_t v439; // q19
  int32x4_t v440; // q10
  int32x4_t v441; // q4
  int32x4_t v442; // q2
  int32x4_t v443; // q19
  int32x4_t v444; // q11
  int32x4_t v445; // q12
  int32x4_t v446; // q7
  int32x4_t v447; // q6
  int32x4_t v448; // q17
  int32x4_t v449; // q11
  int32x4_t v450; // q12
  int32x4_t v451; // q1
  int32x4_t v452; // q3
  int32x4_t v453; // q19
  int32x4_t v454; // q16
  int32x4_t v455; // q11
  int32x4_t v456; // q0
  int32x4_t v457; // q2
  int32x4_t v458; // q16
  int32x4_t v459; // q18
  int32x4_t v460; // q13
  int32x4_t v461; // q4
  int32x4_t v462; // q18
  int32x4_t v463; // q14
  int32x4_t v464; // q5
  int32x4_t v465; // q15
  int32x4_t v466; // q7
  int32x4_t v467; // q10
  int32x4_t v468; // q8
  int32x4_t v469; // q6
  int32x4_t v470; // q5
  int32x4_t v471; // q1
  int32x4_t v472; // q3
  int32x4_t v473; // q9
  int32x4_t v474; // q6
  int32x4_t v475; // q17
  int32x4_t v476; // q0
  int32x4_t v477; // q2
  int32x4_t v478; // q6
  int32x4_t v479; // q16
  int32x4_t v480; // q19
  int32x4_t v481; // q4
  int32x4_t v482; // q16
  int32x4_t v483; // q18
  int32x4_t v484; // q11
  int32x4_t v485; // q12
  int32x4_t v486; // q7
  int32x4_t v487; // q16
  int32x4_t v488; // q6
  int32x4_t v489; // q17
  int32x4_t v490; // q11
  int32x4_t v491; // q1
  int32x4_t v492; // q17
  int32x4_t v493; // q18
  int32x4_t v494; // q19
  int32x4_t v495; // q10
  int32x4_t v496; // q0
  int32x4_t v497; // q3
  int32x4_t v498; // q19
  int32x4_t v499; // q8
  int32x4_t v500; // q12
  int32x4_t v501; // q4
  int32x4_t v502; // q2
  int32x4_t v503; // q13
  int32x4_t v504; // q5
  int32x4_t v505; // q14
  int32x4_t v506; // q7
  int32x4_t v507; // q5
  int32x4_t v508; // q8
  int32x4_t v509; // q6
  int32x4_t v510; // q16
  int32x4_t v511; // q1
  int32x4_t v512; // q6
  int32x4_t v513; // q9
  int32x4_t v514; // q17
  int32x4_t v515; // q18
  int32x4_t v516; // q0
  int32x4_t v517; // q3
  int32x4_t v518; // q17
  int32x4_t v519; // q19
  int32x4_t v520; // q10
  int32x4_t v521; // q4
  int32x4_t v522; // q2
  int32x4_t v523; // q19
  int32x4_t v524; // q11
  int32x4_t v525; // q12
  int32x4_t v526; // q7
  int32x4_t v527; // q6
  int32x4_t v528; // q17
  int32x4_t v529; // q11
  int32x4_t v530; // q12
  int32x4_t v531; // q1
  int32x4_t v532; // q3
  int32x4_t v533; // q19
  int32x4_t v534; // q16
  int32x4_t v535; // q11
  int32x4_t v536; // q0
  int32x4_t v537; // q2
  int32x4_t v538; // q16
  int32x4_t v539; // q18
  int32x4_t v540; // q13
  int32x4_t v541; // q4
  int32x4_t v542; // q18
  int32x4_t v543; // q14
  int32x4_t v544; // q5
  int32x4_t v545; // q15
  int32x4_t v546; // q7
  int32x4_t v547; // q10
  int32x4_t v548; // q8
  int32x4_t v549; // q6
  int32x4_t v550; // q5
  int32x4_t v551; // q1
  int32x4_t v552; // q3
  int32x4_t v553; // q9
  int32x4_t v554; // q6
  int32x4_t v555; // q17
  int32x4_t v556; // q0
  int32x4_t v557; // q2
  int32x4_t v558; // q6
  int32x4_t v559; // q16
  int32x4_t v560; // q19
  int32x4_t v561; // q4
  int32x4_t v562; // q16
  int32x4_t v563; // q18
  int32x4_t v564; // q11
  int32x4_t v565; // q12
  int32x4_t v566; // q7
  int32x4_t v567; // q16
  int32x4_t v568; // q6
  int32x4_t v569; // q17
  int32x4_t v570; // q11
  int32x4_t v571; // q1
  int32x4_t v572; // q17
  int32x4_t v573; // q18
  int32x4_t v574; // q19
  int32x4_t v575; // q10
  int32x4_t v576; // q0
  int32x4_t v577; // q3
  int32x4_t v578; // q19
  int32x4_t v579; // q8
  int32x4_t v580; // q12
  int32x4_t v581; // q4
  int32x4_t v582; // q2
  int32x4_t v583; // q9
  int32x4_t v584; // q5
  int32x4_t v585; // q13
  int32x4_t v586; // q7
  int32x4_t v587; // q16
  int32x4_t v588; // q5
  int32x4_t v589; // q6
  int32x4_t v590; // q11
  int32x4_t v591; // q1
  int32x4_t v592; // q6
  int32x4_t v593; // q17
  int32x4_t v594; // q18
  int32x4_t v595; // q8
  int32x4_t v596; // q0
  int32x4_t v597; // q3
  int32x4_t v598; // q18
  int32x4_t v599; // q19
  int32x4_t v600; // q10
  int32x4_t v601; // q4
  int32x4_t v602; // q2
  int32x4_t v603; // q19
  int32x4_t v604; // q29
  int32x4_t v605; // q27
  int32x4_t v606; // q7
  int32x4_t v607; // q1
  int32x4_t v608; // q4
  int32x4_t v609; // q6
  int32x4_t v610; // q3
  int32x4_t v611; // q16
  int32x4_t v612; // q19
  int32x4_t v613; // q18
  int32x4_t v614; // q17
  int32x4_t v615; // q27
  int32x4_t v616; // q29
  int32x4_t v617; // q30
  int32x4_t v618; // q31
  int32x4_t v619; // q27
  int32x4_t v620; // q29
  int32x4_t v621; // q0
  int32x4_t v622; // q2
  int32x4_t v623; // q5
  int32x4_t v624; // q30
  int32x4_t v625; // q28
  int32x4_t v626; // q7
  int32x4_t v627; // q1
  int32x4_t v628; // q0
  int32x4_t v629; // q4
  int32x4_t v630; // q6
  int32x4_t v631; // q3
  int32x4_t v632; // q2
  int32x4_t v633; // q16
  int32x4_t v634; // q18
  int32x4_t v635; // q19
  int32x4_t v636; // q5
  int32x4_t v637; // q17
  int32x4_t v638; // q23
  int32x4_t v639; // q26
  int32x4_t v640; // q27
  int32x4_t v641; // q28
  int32x4_t v642; // q29
  int32x4_t v643; // q23
  int32x4_t v644; // q26
  int32x4_t v645; // q27
  int32x4_t v646; // q7
  int32x4_t v647; // q1
  int32x4_t v648; // q0
  int32x4_t v649; // q16
  int32x4_t v650; // q6
  int32x4_t v651; // q3
  int32x4_t v652; // q5
  int32x4_t v653; // q18
  int32x4_t v654; // q23
  int32x4_t v655; // q17
  int32x4_t v656; // q25
  int32x4_t v657; // q26
  int32x4_t v658; // q27
  int32x4_t v659; // q23
  int32x4_t v660; // q25
  int32x4_t v661; // q4
  int32x4_t v662; // q2
  int32x4_t v663; // q19
  int32x4_t v664; // q20
  int32x4_t v665; // q24
  int8x16_t v666; // q7
  int8x16_t v667; // q1
  int8x16_t v668; // q0
  int8x16_t v669; // q4
  int32x4_t v670; // q16
  int32x4_t v671; // q3
  int32x4_t v672; // q6
  int32x4_t v673; // q2
  int8x16_t v674; // q5
  int8x16_t v675; // q17
  int8x16_t v676; // q18
  int8x16_t v677; // q19
  int32x4_t v678; // q20
  int32x4_t v679; // q21
  int32x4_t v680; // q23
  int32x4_t v681; // q24
  int64x2_t v682; // q1
  int64x2_t v683; // q2
  int64x2_t v684; // q3
  int64x2_t v685; // q4
  int64x2_t result; // q0
  int64x2_t v687; // q2
  int64x2_t v688; // q3
  int64x2_t v689; // q5
  int64x2_t v690; // q6
  int64x2_t v691; // q7
  int64x2_t v692; // q16
  int64x2_t v693; // q6
  int32x4_t v694; // [xsp+0h] [xbp-1C0h]
  int32x4_t v695; // [xsp+10h] [xbp-1B0h]
  int32x4_t v696; // [xsp+20h] [xbp-1A0h]
  int32x4_t v697; // [xsp+30h] [xbp-190h]
  int8x16_t v698; // [xsp+40h] [xbp-180h]
  int8x16_t v699; // [xsp+50h] [xbp-170h]
  int32x4_t v700; // [xsp+60h] [xbp-160h]
  int32x4_t v701; // [xsp+70h] [xbp-150h]
  int32x4_t v702; // [xsp+90h] [xbp-130h]
  int32x4_t v703; // [xsp+A0h] [xbp-120h]
  int32x4_t v704; // [xsp+C0h] [xbp-100h]
  int32x4_t v705; // [xsp+D0h] [xbp-F0h]
  int32x4_t v706; // [xsp+E0h] [xbp-E0h]
  int32x4_t v707; // [xsp+F0h] [xbp-D0h]
  int32x4_t v708; // [xsp+100h] [xbp-C0h]
  int32x4_t v709; // [xsp+110h] [xbp-B0h]
  int32x4_t v710; // [xsp+120h] [xbp-A0h]
  int32x4_t v711; // [xsp+130h] [xbp-90h]
  int32x4_t v712; // [xsp+140h] [xbp-80h]
  int32x4_t v713; // [xsp+150h] [xbp-70h]
  int32x4_t v714; // [xsp+160h] [xbp-60h]

  v63 = a3 + 2;
  v64 = a3 + 3;
  v65 = a3 + 4;
  v66 = a3;
  v67 = (int32x4_t)vld1q_dup_f32(v66++);
  v68 = a3 + 5;
  v69 = a3 + 6;
  v70 = (int32x4_t)vld1q_dup_f32(v66);
  v71 = (int32x4_t)vld1q_dup_f32(v63);
  v72 = (int32x4_t)vld1q_dup_f32(v64);
  v73 = (int32x4_t)vld1q_dup_f32(v65);
  v74 = (int32x4_t)vld1q_dup_f32(v68);
  v75 = a3 + 7;
  v76 = (int32x4_t)vld1q_dup_f32(v69);
  v77 = (int32x4_t)vld1q_dup_f32(v75);
  if ( a2 )
  {
    v78 = vdup_n_s32(a5);
    v79.i64[0] = v78.u32[0];
    v79.i64[1] = v78.u32[1];
    v80 = (int64x2_t)vandq_s8((int8x16_t)vcltzq_s64(vshlq_n_s64(v79, 0x3Fu)), (int8x16_t)xmmword_10055FAF0);
    v81 = vdupq_n_s64(a4);
    v78.i32[0] = a4;
    v78.i32[1] = a4 + a5;
    v699 = (int8x16_t)vmovn_hight_s64(v78, vaddq_s64(v80, v81));
    v82.i64[0] = a4;
    v82.i64[1] = a4 + a5;
    v698 = (int8x16_t)vaddhn_high_s64(vshrn_n_s64(v82, 0x20u), v80, v81);
    v83 = a7 | a6;
    v84 = a1[1] + 32LL;
    v85 = a1[2] + 32LL;
    v86 = a1[3] + 32LL;
    v87 = *a1 + 32LL;
    v696 = vdupq_n_s32(0xBB67AE85);
    v697 = vdupq_n_s32(0x6A09E667u);
    v694 = vdupq_n_s32(0xA54FF53A);
    v695 = vdupq_n_s32(0x3C6EF372u);
    do
    {
      v700 = v77;
      if ( --a2 )
        v88 = 0;
      else
        v88 = a8;
      v89 = *(int32x4_t *)(v87 - 32);
      v90 = *(int32x4_t *)(v87 - 16);
      v91 = *(int32x4_t *)(v84 - 32);
      v92 = *(int32x4_t *)(v84 - 16);
      v93 = *(int32x4_t *)(v85 - 32);
      v94 = *(int32x4_t *)(v85 - 16);
      v95 = *(int32x4_t *)(v86 - 32);
      v96 = *(int32x4_t *)(v86 - 16);
      v97 = *(int32x4_t *)(v87 + 16);
      v98 = *(int32x4_t *)(v84 + 16);
      v99 = *(int32x4_t *)(v85 + 16);
      v100 = *(int32x4_t *)(v86 + 16);
      v101 = (int64x2_t)vtrn1q_s32(v89, v91);
      v102 = (int64x2_t)vtrn2q_s32(v89, v91);
      v103 = (int64x2_t)vtrn1q_s32(v93, v95);
      v104 = (int64x2_t)vtrn2q_s32(v93, v95);
      v105 = (int32x4_t)vzip2q_s64(v101, v103);
      v106.i64[0] = v101.i64[0];
      v107 = vtrn1q_s32(v90, v92);
      v101.i64[0] = v102.i64[0];
      v108 = vtrn2q_s32(v90, v92);
      v109 = (int64x2_t)vtrn1q_s32(v94, v96);
      v110 = (int64x2_t)vtrn2q_s32(v94, v96);
      v710 = (int32x4_t)vzip2q_s64(v102, v104);
      v711 = (int32x4_t)vzip2q_s64((int64x2_t)v107, v109);
      v106.i64[1] = v103.i64[0];
      v111 = v106;
      v107.i64[1] = v109.i64[0];
      v713 = v106;
      v714 = v107;
      v112 = (int32x4_t)vzip2q_s64((int64x2_t)v108, v110);
      v101.i64[1] = v104.i64[0];
      v113 = (int32x4_t)v101;
      v114 = (int64x2_t)vtrn1q_s32(*(int32x4_t *)v87, *(int32x4_t *)v84);
      v115 = vtrn2q_s32(*(int32x4_t *)v87, *(int32x4_t *)v84);
      v116 = (int64x2_t)vtrn1q_s32(*(int32x4_t *)v85, *(int32x4_t *)v86);
      v108.i64[1] = v110.i64[0];
      v702 = v108;
      v117 = (int64x2_t)vtrn2q_s32(*(int32x4_t *)v85, *(int32x4_t *)v86);
      v118 = (int32x4_t)vzip2q_s64(v114, v116);
      v701 = (int32x4_t)vzip2q_s64((int64x2_t)v115, v117);
      v114.i64[1] = v116.i64[0];
      v119 = (int32x4_t)v114;
      v705 = v105;
      v706 = (int32x4_t)v114;
      v120 = vtrn1q_s32(v97, v98);
      v121 = vtrn2q_s32(v97, v98);
      v122 = (int64x2_t)vtrn1q_s32(v99, v100);
      v115.i64[1] = v117.i64[0];
      v123 = (int64x2_t)vtrn2q_s32(v99, v100);
      v124 = (int32x4_t)vzip2q_s64((int64x2_t)v120, v122);
      v709 = (int32x4_t)vzip2q_s64((int64x2_t)v121, v123);
      v120.i64[1] = v122.i64[0];
      v121.i64[1] = v123.i64[0];
      v125 = vaddq_s32(vaddq_s32(v73, v67), v111);
      v126 = vaddq_s32(vaddq_s32(v74, v70), v105);
      v127 = v105;
      v128 = vaddq_s32(vaddq_s32(v76, v71), v107);
      v129 = vaddq_s32(vaddq_s32(v700, v72), v711);
      v130 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v125, v699));
      v131 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v126, v698));
      v98.i64[0] = 0x4000000040LL;
      v98.i64[1] = 0x4000000040LL;
      v132 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v128, (int8x16_t)v98));
      v133 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8(
                                                 (int8x16_t)v129,
                                                 (int8x16_t)vdupq_n_s32((unsigned __int8)(v88 | v83))));
      v134 = vaddq_s32(v130, v697);
      v135 = vaddq_s32(v131, v696);
      v136 = vaddq_s32(v132, v695);
      v137 = (int32x4_t)veorq_s8((int8x16_t)v135, (int8x16_t)v74);
      v138 = (int32x4_t)veorq_s8((int8x16_t)v134, (int8x16_t)v73);
      v139 = (int32x4_t)veorq_s8((int8x16_t)v136, (int8x16_t)v76);
      v140 = vsriq_n_s32(vshlq_n_s32(v138, 0x14u), v138, 0xCu);
      v141 = vsriq_n_s32(vshlq_n_s32(v137, 0x14u), v137, 0xCu);
      v142 = vsriq_n_s32(vshlq_n_s32(v139, 0x14u), v139, 0xCu);
      v143 = vaddq_s32(v133, v694);
      v144 = (int32x4_t)veorq_s8((int8x16_t)v143, (int8x16_t)v700);
      v145 = vsriq_n_s32(vshlq_n_s32(v144, 0x14u), v144, 0xCu);
      v146 = vaddq_s32(vaddq_s32(v125, v113), v140);
      v147 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v146, (int8x16_t)v130), (int8x16_t)xmmword_1005CAA50);
      v148 = vaddq_s32(v134, v147);
      v149 = (int32x4_t)veorq_s8((int8x16_t)v148, (int8x16_t)v140);
      v150 = vsriq_n_s32(vshlq_n_s32(v149, 0x19u), v149, 7u);
      v151 = vaddq_s32(vaddq_s32(v126, v710), v141);
      v152 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v151, (int8x16_t)v131), (int8x16_t)xmmword_1005CAA50);
      v153 = vaddq_s32(v135, v152);
      v154 = (int32x4_t)veorq_s8((int8x16_t)v153, (int8x16_t)v141);
      v155 = vsriq_n_s32(vshlq_n_s32(v154, 0x19u), v154, 7u);
      v156 = vaddq_s32(vaddq_s32(v128, v108), v142);
      v157 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v156, (int8x16_t)v132), (int8x16_t)xmmword_1005CAA50);
      v158 = vaddq_s32(v136, v157);
      v159 = (int32x4_t)veorq_s8((int8x16_t)v158, (int8x16_t)v142);
      v160 = vsriq_n_s32(vshlq_n_s32(v159, 0x19u), v159, 7u);
      v712 = v112;
      v161 = vaddq_s32(vaddq_s32(v129, v112), v145);
      v162 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v161, (int8x16_t)v133), (int8x16_t)xmmword_1005CAA50);
      v163 = vaddq_s32(v143, v162);
      v164 = (int32x4_t)veorq_s8((int8x16_t)v163, (int8x16_t)v145);
      v165 = vsriq_n_s32(vshlq_n_s32(v164, 0x19u), v164, 7u);
      v166 = vaddq_s32(vaddq_s32(v146, v119), v155);
      v167 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v166, (int8x16_t)v162));
      v168 = vaddq_s32(v158, v167);
      v169 = (int32x4_t)veorq_s8((int8x16_t)v168, (int8x16_t)v155);
      v170 = vsriq_n_s32(vshlq_n_s32(v169, 0x14u), v169, 0xCu);
      v171 = vaddq_s32(vaddq_s32(v151, v118), v160);
      v172 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v171, (int8x16_t)v147));
      v173 = vaddq_s32(v163, v172);
      v174 = (int32x4_t)veorq_s8((int8x16_t)v173, (int8x16_t)v160);
      v175 = vsriq_n_s32(vshlq_n_s32(v174, 0x14u), v174, 0xCu);
      v176 = vaddq_s32(vaddq_s32(v156, v120), v165);
      v177 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v176, (int8x16_t)v152));
      v178 = vaddq_s32(v148, v177);
      v179 = (int32x4_t)veorq_s8((int8x16_t)v178, (int8x16_t)v165);
      v180 = vsriq_n_s32(vshlq_n_s32(v179, 0x14u), v179, 0xCu);
      v181 = vaddq_s32(vaddq_s32(v161, v124), v150);
      v182 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v181, (int8x16_t)v157));
      v183 = vaddq_s32(v153, v182);
      v184 = (int32x4_t)veorq_s8((int8x16_t)v183, (int8x16_t)v150);
      v185 = vsriq_n_s32(vshlq_n_s32(v184, 0x14u), v184, 0xCu);
      v186 = vaddq_s32(vaddq_s32(v166, v115), v170);
      v187 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v186, (int8x16_t)v167), (int8x16_t)xmmword_1005CAA50);
      v188 = vaddq_s32(v168, v187);
      v189 = (int32x4_t)veorq_s8((int8x16_t)v188, (int8x16_t)v170);
      v190 = vsriq_n_s32(vshlq_n_s32(v189, 0x19u), v189, 7u);
      v191 = vaddq_s32(vaddq_s32(v171, v701), v175);
      v192 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v191, (int8x16_t)v172), (int8x16_t)xmmword_1005CAA50);
      v193 = vaddq_s32(v173, v192);
      v194 = (int32x4_t)veorq_s8((int8x16_t)v193, (int8x16_t)v175);
      v195 = vsriq_n_s32(vshlq_n_s32(v194, 0x19u), v194, 7u);
      v196 = vaddq_s32(vaddq_s32(v176, v121), v180);
      v197 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v196, (int8x16_t)v177), (int8x16_t)xmmword_1005CAA50);
      v198 = vaddq_s32(v178, v197);
      v199 = (int32x4_t)veorq_s8((int8x16_t)v198, (int8x16_t)v180);
      v200 = vsriq_n_s32(vshlq_n_s32(v199, 0x19u), v199, 7u);
      v201 = vaddq_s32(vaddq_s32(v181, v709), v185);
      v202 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v201, (int8x16_t)v182), (int8x16_t)xmmword_1005CAA50);
      v203 = vaddq_s32(v183, v202);
      v204 = (int32x4_t)veorq_s8((int8x16_t)v203, (int8x16_t)v185);
      v205 = vsriq_n_s32(vshlq_n_s32(v204, 0x19u), v204, 7u);
      v206 = vaddq_s32(vaddq_s32(v186, v127), v205);
      v207 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v206, (int8x16_t)v192));
      v208 = vaddq_s32(v198, v207);
      v209 = (int32x4_t)veorq_s8((int8x16_t)v208, (int8x16_t)v205);
      v210 = vsriq_n_s32(vshlq_n_s32(v209, 0x14u), v209, 0xCu);
      v211 = vaddq_s32(vaddq_s32(v191, v710), v190);
      v212 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v211, (int8x16_t)v197));
      v213 = vaddq_s32(v203, v212);
      v214 = (int32x4_t)veorq_s8((int8x16_t)v213, (int8x16_t)v190);
      v215 = vsriq_n_s32(vshlq_n_s32(v214, 0x14u), v214, 0xCu);
      v216 = vaddq_s32(vaddq_s32(v196, v112), v195);
      v217 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v216, (int8x16_t)v202));
      v218 = vaddq_s32(v188, v217);
      v219 = (int32x4_t)veorq_s8((int8x16_t)v218, (int8x16_t)v195);
      v220 = vsriq_n_s32(vshlq_n_s32(v219, 0x14u), v219, 0xCu);
      v221 = vaddq_s32(vaddq_s32(v201, v714), v200);
      v222 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v221, (int8x16_t)v187));
      v223 = vaddq_s32(v193, v222);
      v224 = (int32x4_t)veorq_s8((int8x16_t)v223, (int8x16_t)v200);
      v225 = vsriq_n_s32(vshlq_n_s32(v224, 0x14u), v224, 0xCu);
      v226 = vaddq_s32(vaddq_s32(v206, v711), v210);
      v227 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v226, (int8x16_t)v207), (int8x16_t)xmmword_1005CAA50);
      v228 = vaddq_s32(v208, v227);
      v229 = (int32x4_t)veorq_s8((int8x16_t)v228, (int8x16_t)v210);
      v230 = vsriq_n_s32(vshlq_n_s32(v229, 0x19u), v229, 7u);
      v231 = vaddq_s32(vaddq_s32(v211, v118), v215);
      v232 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v231, (int8x16_t)v212), (int8x16_t)xmmword_1005CAA50);
      v233 = vaddq_s32(v213, v232);
      v234 = (int32x4_t)veorq_s8((int8x16_t)v233, (int8x16_t)v215);
      v235 = vsriq_n_s32(vshlq_n_s32(v234, 0x19u), v234, 7u);
      v236 = vaddq_s32(vaddq_s32(v216, v713), v220);
      v237 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v236, (int8x16_t)v217), (int8x16_t)xmmword_1005CAA50);
      v238 = vaddq_s32(v218, v237);
      v239 = (int32x4_t)veorq_s8((int8x16_t)v238, (int8x16_t)v220);
      v240 = vsriq_n_s32(vshlq_n_s32(v239, 0x19u), v239, 7u);
      v241 = vaddq_s32(vaddq_s32(v221, v121), v225);
      v242 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v241, (int8x16_t)v222), (int8x16_t)xmmword_1005CAA50);
      v243 = vaddq_s32(v223, v242);
      v244 = (int32x4_t)veorq_s8((int8x16_t)v243, (int8x16_t)v225);
      v245 = vsriq_n_s32(vshlq_n_s32(v244, 0x19u), v244, 7u);
      v246 = vaddq_s32(vaddq_s32(v226, v113), v235);
      v247 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v246, (int8x16_t)v242));
      v248 = vaddq_s32(v238, v247);
      v249 = (int32x4_t)veorq_s8((int8x16_t)v248, (int8x16_t)v235);
      v250 = vsriq_n_s32(vshlq_n_s32(v249, 0x14u), v249, 0xCu);
      v251 = vaddq_s32(vaddq_s32(v231, v120), v240);
      v252 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v251, (int8x16_t)v227));
      v253 = vaddq_s32(v243, v252);
      v254 = (int32x4_t)veorq_s8((int8x16_t)v253, (int8x16_t)v240);
      v255 = vsriq_n_s32(vshlq_n_s32(v254, 0x14u), v254, 0xCu);
      v256 = vaddq_s32(vaddq_s32(v236, v115), v245);
      v257 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v256, (int8x16_t)v232));
      v258 = vaddq_s32(v228, v257);
      v259 = (int32x4_t)veorq_s8((int8x16_t)v258, (int8x16_t)v245);
      v260 = vsriq_n_s32(vshlq_n_s32(v259, 0x14u), v259, 0xCu);
      v261 = vaddq_s32(vaddq_s32(v241, v709), v230);
      v262 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v261, (int8x16_t)v237));
      v263 = vaddq_s32(v233, v262);
      v264 = (int32x4_t)veorq_s8((int8x16_t)v263, (int8x16_t)v230);
      v265 = vsriq_n_s32(vshlq_n_s32(v264, 0x14u), v264, 0xCu);
      v266 = vaddq_s32(vaddq_s32(v246, v701), v250);
      v267 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v266, (int8x16_t)v247), (int8x16_t)xmmword_1005CAA50);
      v268 = vaddq_s32(v248, v267);
      v269 = (int32x4_t)veorq_s8((int8x16_t)v268, (int8x16_t)v250);
      v270 = vsriq_n_s32(vshlq_n_s32(v269, 0x19u), v269, 7u);
      v271 = vaddq_s32(vaddq_s32(v251, v108), v255);
      v272 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v271, (int8x16_t)v252), (int8x16_t)xmmword_1005CAA50);
      v273 = vaddq_s32(v253, v272);
      v274 = (int32x4_t)veorq_s8((int8x16_t)v273, (int8x16_t)v255);
      v275 = vsriq_n_s32(vshlq_n_s32(v274, 0x19u), v274, 7u);
      v276 = vaddq_s32(vaddq_s32(v256, v124), v260);
      v277 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v276, (int8x16_t)v257), (int8x16_t)xmmword_1005CAA50);
      v278 = vaddq_s32(v258, v277);
      v279 = (int32x4_t)veorq_s8((int8x16_t)v278, (int8x16_t)v260);
      v280 = vsriq_n_s32(vshlq_n_s32(v279, 0x19u), v279, 7u);
      v281 = vaddq_s32(vaddq_s32(v261, v706), v265);
      v282 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v281, (int8x16_t)v262), (int8x16_t)xmmword_1005CAA50);
      v283 = vaddq_s32(v263, v282);
      v284 = (int32x4_t)veorq_s8((int8x16_t)v283, (int8x16_t)v265);
      v285 = vsriq_n_s32(vshlq_n_s32(v284, 0x19u), v284, 7u);
      v286 = vaddq_s32(vaddq_s32(v266, v710), v285);
      v287 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v286, (int8x16_t)v272));
      v288 = vaddq_s32(v278, v287);
      v289 = (int32x4_t)veorq_s8((int8x16_t)v288, (int8x16_t)v285);
      v290 = vsriq_n_s32(vshlq_n_s32(v289, 0x14u), v289, 0xCu);
      v707 = v118;
      v291 = vaddq_s32(vaddq_s32(v271, v118), v270);
      v292 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v291, (int8x16_t)v277));
      v293 = vaddq_s32(v283, v292);
      v294 = (int32x4_t)veorq_s8((int8x16_t)v293, (int8x16_t)v270);
      v295 = vsriq_n_s32(vshlq_n_s32(v294, 0x14u), v294, 0xCu);
      v703 = v121;
      v296 = vaddq_s32(vaddq_s32(v276, v121), v275);
      v297 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v296, (int8x16_t)v282));
      v298 = vaddq_s32(v268, v297);
      v299 = (int32x4_t)veorq_s8((int8x16_t)v298, (int8x16_t)v275);
      v300 = vsriq_n_s32(vshlq_n_s32(v299, 0x14u), v299, 0xCu);
      v301 = vaddq_s32(vaddq_s32(v281, v112), v280);
      v302 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v301, (int8x16_t)v267));
      v303 = vaddq_s32(v273, v302);
      v304 = (int32x4_t)veorq_s8((int8x16_t)v303, (int8x16_t)v280);
      v305 = vsriq_n_s32(vshlq_n_s32(v304, 0x14u), v304, 0xCu);
      v306 = vaddq_s32(vaddq_s32(v286, v714), v290);
      v307 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v306, (int8x16_t)v287), (int8x16_t)xmmword_1005CAA50);
      v308 = vaddq_s32(v288, v307);
      v309 = (int32x4_t)veorq_s8((int8x16_t)v308, (int8x16_t)v290);
      v310 = vsriq_n_s32(vshlq_n_s32(v309, 0x19u), v309, 7u);
      v311 = vaddq_s32(vaddq_s32(v291, v120), v295);
      v312 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v311, (int8x16_t)v292), (int8x16_t)xmmword_1005CAA50);
      v313 = vaddq_s32(v293, v312);
      v314 = (int32x4_t)veorq_s8((int8x16_t)v313, (int8x16_t)v295);
      v315 = vsriq_n_s32(vshlq_n_s32(v314, 0x19u), v314, 7u);
      v316 = vaddq_s32(vaddq_s32(v296, v705), v300);
      v317 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v316, (int8x16_t)v297), (int8x16_t)xmmword_1005CAA50);
      v318 = vaddq_s32(v298, v317);
      v319 = (int32x4_t)veorq_s8((int8x16_t)v318, (int8x16_t)v300);
      v320 = vsriq_n_s32(vshlq_n_s32(v319, 0x19u), v319, 7u);
      v704 = v115;
      v321 = vaddq_s32(vaddq_s32(v301, v124), v305);
      v322 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v321, (int8x16_t)v302), (int8x16_t)xmmword_1005CAA50);
      v323 = vaddq_s32(v303, v322);
      v324 = (int32x4_t)veorq_s8((int8x16_t)v323, (int8x16_t)v305);
      v325 = vsriq_n_s32(vshlq_n_s32(v324, 0x19u), v324, 7u);
      v326 = vaddq_s32(vaddq_s32(v306, v711), v315);
      v327 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v326, (int8x16_t)v322));
      v328 = vaddq_s32(v318, v327);
      v329 = (int32x4_t)veorq_s8((int8x16_t)v328, (int8x16_t)v315);
      v330 = vsriq_n_s32(vshlq_n_s32(v329, 0x14u), v329, 0xCu);
      v331 = vaddq_s32(vaddq_s32(v311, v115), v320);
      v332 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v331, (int8x16_t)v307));
      v333 = vaddq_s32(v323, v332);
      v334 = (int32x4_t)veorq_s8((int8x16_t)v333, (int8x16_t)v320);
      v335 = vsriq_n_s32(vshlq_n_s32(v334, 0x14u), v334, 0xCu);
      v336 = vaddq_s32(vaddq_s32(v316, v701), v325);
      v337 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v336, (int8x16_t)v312));
      v338 = vaddq_s32(v308, v337);
      v339 = (int32x4_t)veorq_s8((int8x16_t)v338, (int8x16_t)v325);
      v340 = vsriq_n_s32(vshlq_n_s32(v339, 0x14u), v339, 0xCu);
      v341 = vaddq_s32(vaddq_s32(v321, v706), v310);
      v342 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v341, (int8x16_t)v317));
      v343 = vaddq_s32(v313, v342);
      v344 = (int32x4_t)veorq_s8((int8x16_t)v343, (int8x16_t)v310);
      v345 = vsriq_n_s32(vshlq_n_s32(v344, 0x14u), v344, 0xCu);
      v346 = vaddq_s32(vaddq_s32(v326, v108), v330);
      v347 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v346, (int8x16_t)v327), (int8x16_t)xmmword_1005CAA50);
      v348 = vaddq_s32(v328, v347);
      v349 = (int32x4_t)veorq_s8((int8x16_t)v348, (int8x16_t)v330);
      v350 = vsriq_n_s32(vshlq_n_s32(v349, 0x19u), v349, 7u);
      v351 = vaddq_s32(vaddq_s32(v331, v713), v335);
      v352 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v351, (int8x16_t)v332), (int8x16_t)xmmword_1005CAA50);
      v353 = vaddq_s32(v333, v352);
      v354 = (int32x4_t)veorq_s8((int8x16_t)v353, (int8x16_t)v335);
      v355 = vsriq_n_s32(vshlq_n_s32(v354, 0x19u), v354, 7u);
      v356 = vaddq_s32(vaddq_s32(v336, v709), v340);
      v357 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v356, (int8x16_t)v337), (int8x16_t)xmmword_1005CAA50);
      v358 = vaddq_s32(v338, v357);
      v359 = (int32x4_t)veorq_s8((int8x16_t)v358, (int8x16_t)v340);
      v360 = vsriq_n_s32(vshlq_n_s32(v359, 0x19u), v359, 7u);
      v361 = vaddq_s32(vaddq_s32(v341, v113), v345);
      v362 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v361, (int8x16_t)v342), (int8x16_t)xmmword_1005CAA50);
      v363 = vaddq_s32(v343, v362);
      v364 = (int32x4_t)veorq_s8((int8x16_t)v363, (int8x16_t)v345);
      v365 = vsriq_n_s32(vshlq_n_s32(v364, 0x19u), v364, 7u);
      v366 = vaddq_s32(vaddq_s32(v346, v118), v365);
      v367 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v366, (int8x16_t)v352));
      v368 = vaddq_s32(v358, v367);
      v369 = (int32x4_t)veorq_s8((int8x16_t)v368, (int8x16_t)v365);
      v370 = vsriq_n_s32(vshlq_n_s32(v369, 0x14u), v369, 0xCu);
      v708 = v120;
      v371 = vaddq_s32(vaddq_s32(v351, v120), v350);
      v372 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v371, (int8x16_t)v357));
      v373 = vaddq_s32(v363, v372);
      v374 = (int32x4_t)veorq_s8((int8x16_t)v373, (int8x16_t)v350);
      v375 = vsriq_n_s32(vshlq_n_s32(v374, 0x14u), v374, 0xCu);
      v376 = vaddq_s32(vaddq_s32(v356, v124), v355);
      v377 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v376, (int8x16_t)v362));
      v378 = vaddq_s32(v348, v377);
      v379 = (int32x4_t)veorq_s8((int8x16_t)v378, (int8x16_t)v355);
      v380 = vsriq_n_s32(vshlq_n_s32(v379, 0x14u), v379, 0xCu);
      v381 = vaddq_s32(vaddq_s32(v361, v121), v360);
      v382 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v381, (int8x16_t)v347));
      v383 = vaddq_s32(v353, v382);
      v384 = (int32x4_t)veorq_s8((int8x16_t)v383, (int8x16_t)v360);
      v385 = vsriq_n_s32(vshlq_n_s32(v384, 0x14u), v384, 0xCu);
      v386 = vaddq_s32(vaddq_s32(v366, v712), v370);
      v387 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v386, (int8x16_t)v367), (int8x16_t)xmmword_1005CAA50);
      v388 = vaddq_s32(v368, v387);
      v389 = (int32x4_t)veorq_s8((int8x16_t)v388, (int8x16_t)v370);
      v390 = vsriq_n_s32(vshlq_n_s32(v389, 0x19u), v389, 7u);
      v391 = vaddq_s32(vaddq_s32(v371, v115), v375);
      v392 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v391, (int8x16_t)v372), (int8x16_t)xmmword_1005CAA50);
      v393 = vaddq_s32(v373, v392);
      v394 = (int32x4_t)veorq_s8((int8x16_t)v393, (int8x16_t)v375);
      v395 = vsriq_n_s32(vshlq_n_s32(v394, 0x19u), v394, 7u);
      v396 = vaddq_s32(vaddq_s32(v376, v710), v380);
      v397 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v396, (int8x16_t)v377), (int8x16_t)xmmword_1005CAA50);
      v398 = vaddq_s32(v378, v397);
      v399 = (int32x4_t)veorq_s8((int8x16_t)v398, (int8x16_t)v380);
      v400 = vsriq_n_s32(vshlq_n_s32(v399, 0x19u), v399, 7u);
      v401 = vaddq_s32(vaddq_s32(v381, v709), v385);
      v402 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v401, (int8x16_t)v382), (int8x16_t)xmmword_1005CAA50);
      v403 = vaddq_s32(v383, v402);
      v404 = (int32x4_t)veorq_s8((int8x16_t)v403, (int8x16_t)v385);
      v405 = vsriq_n_s32(vshlq_n_s32(v404, 0x19u), v404, 7u);
      v406 = vaddq_s32(vaddq_s32(v386, v714), v395);
      v407 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v406, (int8x16_t)v402));
      v408 = vaddq_s32(v398, v407);
      v409 = (int32x4_t)veorq_s8((int8x16_t)v408, (int8x16_t)v395);
      v410 = vsriq_n_s32(vshlq_n_s32(v409, 0x14u), v409, 0xCu);
      v411 = vaddq_s32(vaddq_s32(v391, v701), v400);
      v412 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v411, (int8x16_t)v387));
      v413 = vaddq_s32(v403, v412);
      v414 = (int32x4_t)veorq_s8((int8x16_t)v413, (int8x16_t)v400);
      v415 = vsriq_n_s32(vshlq_n_s32(v414, 0x14u), v414, 0xCu);
      v416 = vaddq_s32(vaddq_s32(v396, v702), v405);
      v417 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v416, (int8x16_t)v392));
      v418 = vaddq_s32(v388, v417);
      v419 = (int32x4_t)veorq_s8((int8x16_t)v418, (int8x16_t)v405);
      v420 = vsriq_n_s32(vshlq_n_s32(v419, 0x14u), v419, 0xCu);
      v421 = vaddq_s32(vaddq_s32(v401, v113), v390);
      v422 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v421, (int8x16_t)v397));
      v423 = vaddq_s32(v393, v422);
      v424 = (int32x4_t)veorq_s8((int8x16_t)v423, (int8x16_t)v390);
      v425 = vsriq_n_s32(vshlq_n_s32(v424, 0x14u), v424, 0xCu);
      v426 = vaddq_s32(vaddq_s32(v406, v713), v410);
      v427 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v426, (int8x16_t)v407), (int8x16_t)xmmword_1005CAA50);
      v428 = vaddq_s32(v408, v427);
      v429 = (int32x4_t)veorq_s8((int8x16_t)v428, (int8x16_t)v410);
      v430 = vsriq_n_s32(vshlq_n_s32(v429, 0x19u), v429, 7u);
      v431 = vaddq_s32(vaddq_s32(v411, v705), v415);
      v432 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v431, (int8x16_t)v412), (int8x16_t)xmmword_1005CAA50);
      v433 = vaddq_s32(v413, v432);
      v434 = (int32x4_t)veorq_s8((int8x16_t)v433, (int8x16_t)v415);
      v435 = vsriq_n_s32(vshlq_n_s32(v434, 0x19u), v434, 7u);
      v436 = vaddq_s32(vaddq_s32(v416, v706), v420);
      v437 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v436, (int8x16_t)v417), (int8x16_t)xmmword_1005CAA50);
      v438 = vaddq_s32(v418, v437);
      v439 = (int32x4_t)veorq_s8((int8x16_t)v438, (int8x16_t)v420);
      v440 = vsriq_n_s32(vshlq_n_s32(v439, 0x19u), v439, 7u);
      v441 = vaddq_s32(vaddq_s32(v421, v711), v425);
      v442 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v441, (int8x16_t)v422), (int8x16_t)xmmword_1005CAA50);
      v443 = vaddq_s32(v423, v442);
      v444 = (int32x4_t)veorq_s8((int8x16_t)v443, (int8x16_t)v425);
      v445 = vsriq_n_s32(vshlq_n_s32(v444, 0x19u), v444, 7u);
      v446 = vaddq_s32(vaddq_s32(v426, v120), v445);
      v447 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v446, (int8x16_t)v432));
      v448 = vaddq_s32(v438, v447);
      v449 = (int32x4_t)veorq_s8((int8x16_t)v448, (int8x16_t)v445);
      v450 = vsriq_n_s32(vshlq_n_s32(v449, 0x14u), v449, 0xCu);
      v451 = vaddq_s32(vaddq_s32(v431, v115), v430);
      v452 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v451, (int8x16_t)v437));
      v453 = vaddq_s32(v443, v452);
      v454 = (int32x4_t)veorq_s8((int8x16_t)v453, (int8x16_t)v430);
      v455 = vsriq_n_s32(vshlq_n_s32(v454, 0x14u), v454, 0xCu);
      v456 = vaddq_s32(vaddq_s32(v436, v709), v435);
      v457 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v456, (int8x16_t)v442));
      v458 = vaddq_s32(v428, v457);
      v459 = (int32x4_t)veorq_s8((int8x16_t)v458, (int8x16_t)v435);
      v460 = vsriq_n_s32(vshlq_n_s32(v459, 0x14u), v459, 0xCu);
      v461 = vaddq_s32(vaddq_s32(v441, v124), v440);
      v462 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v461, (int8x16_t)v427));
      v463 = vaddq_s32(v433, v462);
      v464 = (int32x4_t)veorq_s8((int8x16_t)v463, (int8x16_t)v440);
      v465 = vsriq_n_s32(vshlq_n_s32(v464, 0x14u), v464, 0xCu);
      v466 = vaddq_s32(vaddq_s32(v446, v121), v450);
      v467 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v466, (int8x16_t)v447), (int8x16_t)xmmword_1005CAA50);
      v468 = vaddq_s32(v448, v467);
      v469 = (int32x4_t)veorq_s8((int8x16_t)v468, (int8x16_t)v450);
      v470 = vsriq_n_s32(vshlq_n_s32(v469, 0x19u), v469, 7u);
      v471 = vaddq_s32(vaddq_s32(v451, v701), v455);
      v472 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v471, (int8x16_t)v452), (int8x16_t)xmmword_1005CAA50);
      v473 = vaddq_s32(v453, v472);
      v474 = (int32x4_t)veorq_s8((int8x16_t)v473, (int8x16_t)v455);
      v475 = vsriq_n_s32(vshlq_n_s32(v474, 0x19u), v474, 7u);
      v476 = vaddq_s32(vaddq_s32(v456, v118), v460);
      v477 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v476, (int8x16_t)v457), (int8x16_t)xmmword_1005CAA50);
      v478 = vaddq_s32(v458, v477);
      v479 = (int32x4_t)veorq_s8((int8x16_t)v478, (int8x16_t)v460);
      v480 = vsriq_n_s32(vshlq_n_s32(v479, 0x19u), v479, 7u);
      v481 = vaddq_s32(vaddq_s32(v461, v706), v465);
      v482 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v481, (int8x16_t)v462), (int8x16_t)xmmword_1005CAA50);
      v483 = vaddq_s32(v463, v482);
      v484 = (int32x4_t)veorq_s8((int8x16_t)v483, (int8x16_t)v465);
      v485 = vsriq_n_s32(vshlq_n_s32(v484, 0x19u), v484, 7u);
      v486 = vaddq_s32(vaddq_s32(v466, v712), v475);
      v487 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v486, (int8x16_t)v482));
      v488 = vaddq_s32(v478, v487);
      v489 = (int32x4_t)veorq_s8((int8x16_t)v488, (int8x16_t)v475);
      v490 = vsriq_n_s32(vshlq_n_s32(v489, 0x14u), v489, 0xCu);
      v491 = vaddq_s32(vaddq_s32(v471, v702), v480);
      v492 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v491, (int8x16_t)v467));
      v493 = vaddq_s32(v483, v492);
      v494 = (int32x4_t)veorq_s8((int8x16_t)v493, (int8x16_t)v480);
      v495 = vsriq_n_s32(vshlq_n_s32(v494, 0x14u), v494, 0xCu);
      v496 = vaddq_s32(vaddq_s32(v476, v713), v485);
      v497 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v496, (int8x16_t)v472));
      v498 = vaddq_s32(v468, v497);
      v499 = (int32x4_t)veorq_s8((int8x16_t)v498, (int8x16_t)v485);
      v500 = vsriq_n_s32(vshlq_n_s32(v499, 0x14u), v499, 0xCu);
      v501 = vaddq_s32(vaddq_s32(v481, v711), v470);
      v502 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v501, (int8x16_t)v477));
      v503 = vaddq_s32(v473, v502);
      v504 = (int32x4_t)veorq_s8((int8x16_t)v503, (int8x16_t)v470);
      v505 = vsriq_n_s32(vshlq_n_s32(v504, 0x14u), v504, 0xCu);
      v506 = vaddq_s32(vaddq_s32(v486, v705), v490);
      v507 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v506, (int8x16_t)v487), (int8x16_t)xmmword_1005CAA50);
      v508 = vaddq_s32(v488, v507);
      v509 = (int32x4_t)veorq_s8((int8x16_t)v508, (int8x16_t)v490);
      v510 = vsriq_n_s32(vshlq_n_s32(v509, 0x19u), v509, 7u);
      v511 = vaddq_s32(vaddq_s32(v491, v710), v495);
      v512 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v511, (int8x16_t)v492), (int8x16_t)xmmword_1005CAA50);
      v513 = vaddq_s32(v493, v512);
      v514 = (int32x4_t)veorq_s8((int8x16_t)v513, (int8x16_t)v495);
      v515 = vsriq_n_s32(vshlq_n_s32(v514, 0x19u), v514, 7u);
      v516 = vaddq_s32(vaddq_s32(v496, v113), v500);
      v517 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v516, (int8x16_t)v497), (int8x16_t)xmmword_1005CAA50);
      v518 = vaddq_s32(v498, v517);
      v519 = (int32x4_t)veorq_s8((int8x16_t)v518, (int8x16_t)v500);
      v520 = vsriq_n_s32(vshlq_n_s32(v519, 0x19u), v519, 7u);
      v521 = vaddq_s32(vaddq_s32(v501, v714), v505);
      v522 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v521, (int8x16_t)v502), (int8x16_t)xmmword_1005CAA50);
      v523 = vaddq_s32(v503, v522);
      v524 = (int32x4_t)veorq_s8((int8x16_t)v523, (int8x16_t)v505);
      v525 = vsriq_n_s32(vshlq_n_s32(v524, 0x19u), v524, 7u);
      v526 = vaddq_s32(vaddq_s32(v506, v115), v525);
      v527 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v526, (int8x16_t)v512));
      v528 = vaddq_s32(v518, v527);
      v529 = (int32x4_t)veorq_s8((int8x16_t)v528, (int8x16_t)v525);
      v530 = vsriq_n_s32(vshlq_n_s32(v529, 0x14u), v529, 0xCu);
      v531 = vaddq_s32(vaddq_s32(v511, v701), v510);
      v532 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v531, (int8x16_t)v517));
      v533 = vaddq_s32(v523, v532);
      v534 = (int32x4_t)veorq_s8((int8x16_t)v533, (int8x16_t)v510);
      v535 = vsriq_n_s32(vshlq_n_s32(v534, 0x14u), v534, 0xCu);
      v536 = vaddq_s32(vaddq_s32(v516, v706), v515);
      v537 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v536, (int8x16_t)v522));
      v538 = vaddq_s32(v508, v537);
      v539 = (int32x4_t)veorq_s8((int8x16_t)v538, (int8x16_t)v515);
      v540 = vsriq_n_s32(vshlq_n_s32(v539, 0x14u), v539, 0xCu);
      v541 = vaddq_s32(vaddq_s32(v521, v709), v520);
      v542 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v541, (int8x16_t)v507));
      v543 = vaddq_s32(v513, v542);
      v544 = (int32x4_t)veorq_s8((int8x16_t)v543, (int8x16_t)v520);
      v545 = vsriq_n_s32(vshlq_n_s32(v544, 0x14u), v544, 0xCu);
      v546 = vaddq_s32(vaddq_s32(v526, v124), v530);
      v547 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v546, (int8x16_t)v527), (int8x16_t)xmmword_1005CAA50);
      v548 = vaddq_s32(v528, v547);
      v549 = (int32x4_t)veorq_s8((int8x16_t)v548, (int8x16_t)v530);
      v550 = vsriq_n_s32(vshlq_n_s32(v549, 0x19u), v549, 7u);
      v551 = vaddq_s32(vaddq_s32(v531, v702), v535);
      v552 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v551, (int8x16_t)v532), (int8x16_t)xmmword_1005CAA50);
      v553 = vaddq_s32(v533, v552);
      v554 = (int32x4_t)veorq_s8((int8x16_t)v553, (int8x16_t)v535);
      v555 = vsriq_n_s32(vshlq_n_s32(v554, 0x19u), v554, 7u);
      v556 = vaddq_s32(vaddq_s32(v536, v120), v540);
      v557 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v556, (int8x16_t)v537), (int8x16_t)xmmword_1005CAA50);
      v558 = vaddq_s32(v538, v557);
      v559 = (int32x4_t)veorq_s8((int8x16_t)v558, (int8x16_t)v540);
      v560 = vsriq_n_s32(vshlq_n_s32(v559, 0x19u), v559, 7u);
      v561 = vaddq_s32(vaddq_s32(v541, v113), v545);
      v562 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v561, (int8x16_t)v542), (int8x16_t)xmmword_1005CAA50);
      v563 = vaddq_s32(v543, v562);
      v564 = (int32x4_t)veorq_s8((int8x16_t)v563, (int8x16_t)v545);
      v565 = vsriq_n_s32(vshlq_n_s32(v564, 0x19u), v564, 7u);
      v566 = vaddq_s32(vaddq_s32(v546, v121), v555);
      v567 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v566, (int8x16_t)v562));
      v568 = vaddq_s32(v558, v567);
      v569 = (int32x4_t)veorq_s8((int8x16_t)v568, (int8x16_t)v555);
      v570 = vsriq_n_s32(vshlq_n_s32(v569, 0x14u), v569, 0xCu);
      v571 = vaddq_s32(vaddq_s32(v551, v713), v560);
      v572 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v571, (int8x16_t)v547));
      v573 = vaddq_s32(v563, v572);
      v574 = (int32x4_t)veorq_s8((int8x16_t)v573, (int8x16_t)v560);
      v575 = vsriq_n_s32(vshlq_n_s32(v574, 0x14u), v574, 0xCu);
      v576 = vaddq_s32(vaddq_s32(v556, v705), v565);
      v577 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v576, (int8x16_t)v552));
      v578 = vaddq_s32(v548, v577);
      v579 = (int32x4_t)veorq_s8((int8x16_t)v578, (int8x16_t)v565);
      v580 = vsriq_n_s32(vshlq_n_s32(v579, 0x14u), v579, 0xCu);
      v581 = vaddq_s32(vaddq_s32(v561, v714), v550);
      v582 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v581, (int8x16_t)v557));
      v583 = vaddq_s32(v553, v582);
      v584 = (int32x4_t)veorq_s8((int8x16_t)v583, (int8x16_t)v550);
      v585 = vsriq_n_s32(vshlq_n_s32(v584, 0x14u), v584, 0xCu);
      v586 = vaddq_s32(vaddq_s32(v566, v710), v570);
      v587 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v586, (int8x16_t)v567), (int8x16_t)xmmword_1005CAA50);
      v588 = vaddq_s32(v568, v587);
      v589 = (int32x4_t)veorq_s8((int8x16_t)v588, (int8x16_t)v570);
      v590 = vsriq_n_s32(vshlq_n_s32(v589, 0x19u), v589, 7u);
      v591 = vaddq_s32(vaddq_s32(v571, v118), v575);
      v592 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v591, (int8x16_t)v572), (int8x16_t)xmmword_1005CAA50);
      v593 = vaddq_s32(v573, v592);
      v594 = (int32x4_t)veorq_s8((int8x16_t)v593, (int8x16_t)v575);
      v595 = vsriq_n_s32(vshlq_n_s32(v594, 0x19u), v594, 7u);
      v596 = vaddq_s32(vaddq_s32(v576, v711), v580);
      v597 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v596, (int8x16_t)v577), (int8x16_t)xmmword_1005CAA50);
      v598 = vaddq_s32(v578, v597);
      v599 = (int32x4_t)veorq_s8((int8x16_t)v598, (int8x16_t)v580);
      v600 = vsriq_n_s32(vshlq_n_s32(v599, 0x19u), v599, 7u);
      v601 = vaddq_s32(vaddq_s32(v581, v712), v585);
      v602 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v601, (int8x16_t)v582), (int8x16_t)xmmword_1005CAA50);
      v603 = vaddq_s32(v583, v602);
      v604 = (int32x4_t)veorq_s8((int8x16_t)v603, (int8x16_t)v585);
      v605 = vsriq_n_s32(vshlq_n_s32(v604, 0x19u), v604, 7u);
      v606 = vaddq_s32(vaddq_s32(v586, v701), v605);
      v607 = vaddq_s32(vaddq_s32(v591, v702), v590);
      v608 = vaddq_s32(vaddq_s32(v601, v706), v600);
      v609 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v606, (int8x16_t)v592));
      v610 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v607, (int8x16_t)v597));
      v611 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v608, (int8x16_t)v587));
      v612 = vaddq_s32(v603, v610);
      v613 = vaddq_s32(v598, v609);
      v614 = vaddq_s32(v593, v611);
      v615 = (int32x4_t)veorq_s8((int8x16_t)v613, (int8x16_t)v605);
      v616 = (int32x4_t)veorq_s8((int8x16_t)v612, (int8x16_t)v590);
      v617 = (int32x4_t)veorq_s8((int8x16_t)v614, (int8x16_t)v600);
      v618 = vsriq_n_s32(vshlq_n_s32(v615, 0x14u), v615, 0xCu);
      v619 = vsriq_n_s32(vshlq_n_s32(v616, 0x14u), v616, 0xCu);
      v620 = vsriq_n_s32(vshlq_n_s32(v617, 0x14u), v617, 0xCu);
      v621 = vaddq_s32(vaddq_s32(v596, v113), v595);
      v622 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v621, (int8x16_t)v602));
      v623 = vaddq_s32(v588, v622);
      v624 = (int32x4_t)veorq_s8((int8x16_t)v623, (int8x16_t)v595);
      v625 = vsriq_n_s32(vshlq_n_s32(v624, 0x14u), v624, 0xCu);
      v626 = vaddq_s32(vaddq_s32(v606, v709), v618);
      v627 = vaddq_s32(vaddq_s32(v607, v713), v619);
      v628 = vaddq_s32(vaddq_s32(v621, v704), v625);
      v629 = vaddq_s32(vaddq_s32(v608, v711), v620);
      v630 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v626, (int8x16_t)v609), (int8x16_t)xmmword_1005CAA50);
      v631 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v627, (int8x16_t)v610), (int8x16_t)xmmword_1005CAA50);
      v632 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v628, (int8x16_t)v622), (int8x16_t)xmmword_1005CAA50);
      v633 = (int32x4_t)vqtbl1q_s8(veorq_s8((int8x16_t)v629, (int8x16_t)v611), (int8x16_t)xmmword_1005CAA50);
      v634 = vaddq_s32(v613, v630);
      v635 = vaddq_s32(v612, v631);
      v636 = vaddq_s32(v623, v632);
      v637 = vaddq_s32(v614, v633);
      v638 = (int32x4_t)veorq_s8((int8x16_t)v634, (int8x16_t)v618);
      v639 = (int32x4_t)veorq_s8((int8x16_t)v635, (int8x16_t)v619);
      v640 = (int32x4_t)veorq_s8((int8x16_t)v636, (int8x16_t)v625);
      v641 = (int32x4_t)veorq_s8((int8x16_t)v637, (int8x16_t)v620);
      v642 = vsriq_n_s32(vshlq_n_s32(v638, 0x19u), v638, 7u);
      v643 = vsriq_n_s32(vshlq_n_s32(v639, 0x19u), v639, 7u);
      v644 = vsriq_n_s32(vshlq_n_s32(v640, 0x19u), v640, 7u);
      v645 = vsriq_n_s32(vshlq_n_s32(v641, 0x19u), v641, 7u);
      v646 = vaddq_s32(vaddq_s32(v626, v124), v643);
      v647 = vaddq_s32(vaddq_s32(v627, v705), v644);
      v648 = vaddq_s32(vaddq_s32(v628, v710), v645);
      v649 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v646, (int8x16_t)v633));
      v650 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v647, (int8x16_t)v630));
      v651 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v648, (int8x16_t)v631));
      v652 = vaddq_s32(v636, v649);
      v653 = vaddq_s32(v634, v651);
      v654 = (int32x4_t)veorq_s8((int8x16_t)v652, (int8x16_t)v643);
      v655 = vaddq_s32(v637, v650);
      v656 = (int32x4_t)veorq_s8((int8x16_t)v655, (int8x16_t)v644);
      v657 = (int32x4_t)veorq_s8((int8x16_t)v653, (int8x16_t)v645);
      v658 = vsriq_n_s32(vshlq_n_s32(v654, 0x14u), v654, 0xCu);
      v659 = vsriq_n_s32(vshlq_n_s32(v656, 0x14u), v656, 0xCu);
      v660 = vsriq_n_s32(vshlq_n_s32(v657, 0x14u), v657, 0xCu);
      v661 = vaddq_s32(vaddq_s32(v629, v712), v642);
      v662 = (int32x4_t)vrev32q_s16((int16x8_t)veorq_s8((int8x16_t)v661, (int8x16_t)v632));
      v663 = vaddq_s32(v635, v662);
      v664 = (int32x4_t)veorq_s8((int8x16_t)v663, (int8x16_t)v642);
      v665 = vsriq_n_s32(vshlq_n_s32(v664, 0x14u), v664, 0xCu);
      v666 = (int8x16_t)vaddq_s32(vaddq_s32(v646, v707), v658);
      v667 = (int8x16_t)vaddq_s32(vaddq_s32(v647, v708), v659);
      v668 = (int8x16_t)vaddq_s32(vaddq_s32(v648, v714), v660);
      v669 = (int8x16_t)vaddq_s32(vaddq_s32(v661, v703), v665);
      v670 = (int32x4_t)vqtbl1q_s8(veorq_s8(v666, (int8x16_t)v649), (int8x16_t)xmmword_1005CAA50);
      v671 = (int32x4_t)vqtbl1q_s8(veorq_s8(v668, (int8x16_t)v651), (int8x16_t)xmmword_1005CAA50);
      v672 = (int32x4_t)vqtbl1q_s8(veorq_s8(v667, (int8x16_t)v650), (int8x16_t)xmmword_1005CAA50);
      v673 = (int32x4_t)vqtbl1q_s8(veorq_s8(v669, (int8x16_t)v662), (int8x16_t)xmmword_1005CAA50);
      v674 = (int8x16_t)vaddq_s32(v652, v670);
      v675 = (int8x16_t)vaddq_s32(v655, v672);
      v676 = (int8x16_t)vaddq_s32(v653, v671);
      v677 = (int8x16_t)vaddq_s32(v663, v673);
      v678 = (int32x4_t)veorq_s8(v674, (int8x16_t)v658);
      v679 = (int32x4_t)veorq_s8(v675, (int8x16_t)v659);
      v680 = (int32x4_t)veorq_s8(v676, (int8x16_t)v660);
      v681 = (int32x4_t)veorq_s8(v677, (int8x16_t)v665);
      v67 = (int32x4_t)veorq_s8(v676, v666);
      v70 = (int32x4_t)veorq_s8(v677, v667);
      v71 = (int32x4_t)veorq_s8(v674, v668);
      v72 = (int32x4_t)veorq_s8(v675, v669);
      v73 = (int32x4_t)veorq_s8((int8x16_t)vsriq_n_s32(vshlq_n_s32(v681, 0x19u), v681, 7u), (int8x16_t)v672);
      v74 = (int32x4_t)veorq_s8((int8x16_t)vsriq_n_s32(vshlq_n_s32(v678, 0x19u), v678, 7u), (int8x16_t)v671);
      v76 = (int32x4_t)veorq_s8((int8x16_t)vsriq_n_s32(vshlq_n_s32(v679, 0x19u), v679, 7u), (int8x16_t)v673);
      v77 = (int32x4_t)veorq_s8((int8x16_t)vsriq_n_s32(vshlq_n_s32(v680, 0x19u), v680, 7u), (int8x16_t)v670);
      v84 += 64;
      v85 += 64;
      v86 += 64;
      v87 += 64;
      v83 = a6;
    }
    while ( a2 );
  }
  result = (int64x2_t)vtrn1q_s32(v67, v70);
  v682 = (int64x2_t)vtrn2q_s32(v67, v70);
  v683 = (int64x2_t)vtrn1q_s32(v71, v72);
  v684 = (int64x2_t)vtrn2q_s32(v71, v72);
  v685 = vzip2q_s64(result, v683);
  result.i64[1] = v683.i64[0];
  v687 = vzip2q_s64(v682, v684);
  v682.i64[1] = v684.i64[0];
  v688 = (int64x2_t)vtrn1q_s32(v73, v74);
  v689 = (int64x2_t)vtrn2q_s32(v73, v74);
  v690 = (int64x2_t)vtrn1q_s32(v76, v77);
  v691 = (int64x2_t)vtrn2q_s32(v76, v77);
  v692 = vzip2q_s64(v688, v690);
  v688.i64[1] = v690.i64[0];
  v693 = vzip2q_s64(v689, v691);
  v689.i64[1] = v691.i64[0];
  *a9 = result;
  a9[1] = v688;
  a9[2] = v682;
  a9[3] = v689;
  a9[4] = v685;
  a9[5] = v692;
  a9[6] = v687;
  a9[7] = v693;
  return result;
}
