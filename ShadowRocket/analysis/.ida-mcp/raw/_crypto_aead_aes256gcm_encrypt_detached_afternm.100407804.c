// _crypto_aead_aes256gcm_encrypt_detached_afternm @ 0x100407804
__int64 __fastcall crypto_aead_aes256gcm_encrypt_detached_afternm(
        int8x16_t *a1,
        int8x16_t *a2,
        _QWORD *a3,
        __int64 a4,
        size_t a5,
        __int64 a6,
        unsigned __int64 a7,
        __int64 a8,
        int8x16_t a13,
        int8x16_t a26,
        int8x16_t a27,
        int8x16_t a28,
        int8x16_t a29,
        int8x16_t a30,
        int8x16_t a31,
        __int64 a9,
        __int128 *a10,
        __int64 a11,
        __int64 a12,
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
        __int128 *a47)
{
  int8x16_t v55; // q0
  int64x2_t v56; // q21
  __int64 i; // x9
  int8x16_t v58; // q1
  __int64 v59; // x9
  __int64 j; // x9
  __int64 v68; // x11
  __int64 v72; // x9
  int8x16_t v74; // q2
  int8x16_t v76; // q2
  int8x16_t v77; // q2
  int8x16_t v78; // q2
  int8x16_t v79; // q3
  __int64 v80; // x9
  __int64 result; // x0
  __int64 v82; // x10
  int8x16_t *v83; // x11
  __int64 v84; // x12
  int8x16_t *v85; // x14
  __int64 v86; // x17
  __int64 v87; // x0
  __int64 v88; // x1
  int8x16_t v89; // q4
  __int64 v90; // x0
  __int64 k; // x0
  __int64 v95; // x1
  __int64 v99; // x0
  int8x16_t v101; // q5
  int8x16_t *v103; // x17
  int8x16_t v104; // q5
  int8x16_t v105; // q5
  int8x16_t v106; // q5
  uint64x2_t v107; // q5
  int8x16_t v108; // q4
  uint64x2_t v109; // q6
  int8x16_t v110; // q3
  int8x16_t v111; // q4
  int8x16_t v112; // q5
  int8x16_t *v113; // x0
  __int64 m; // x1
  uint64x2_t v115; // q6
  int8x16_t v116; // t1
  int8x16_t v117; // q7
  uint64x2_t v118; // q7
  __int64 n; // x0
  int8x16_t v120; // q6
  __int64 v121; // x0
  __int64 ii; // x0
  __int64 v126; // x1
  __int64 v130; // x0
  int8x16_t v132; // q7
  __int64 v134; // x0
  int8x16_t v135; // q7
  int8x16_t v136; // q7
  int8x16_t v137; // q7
  uint64x2_t *v138; // x1
  uint64x2_t v139; // t1
  int8x16_t v140; // q7
  uint64x2_t v141; // q7
  int8x16_t v142; // q4
  int8x16_t v143; // q4
  uint64x2_t v144; // q2
  int8x16_t v145; // q0
  uint64x2_t v146; // q3
  int8x16_t v147; // q0
  int8x16_t v148; // q1
  int8x16_t v149; // q2
  uint64x2_t *v150; // x11
  __int64 v151; // x12
  uint64x2_t v152; // t1
  int8x16_t v153; // q4
  uint64x2_t v154; // q4
  int8x16_t v155; // q1
  int8x16_t v156; // q1
  __int64 jj; // x10
  int8x16_t v158; // q1
  __int64 v159; // x10
  __int64 kk; // x10
  __int64 v164; // x12
  __int64 v168; // x10
  int8x16_t v170; // q2
  int8x16_t *v172; // x11
  int8x16_t v173; // q2
  int8x16_t v174; // q2
  int8x16_t v175; // q2
  __int64 v176; // x10
  __int64 v177; // x0
  int8x16_t v178; // q3
  unsigned __int64 v179; // x15
  unsigned __int64 v180; // x17
  __int64 v181; // x9
  __int64 v182; // x16
  __int64 v183; // x15
  int8x16_t v184; // q4
  __int64 v185; // x15
  __int64 mm; // x15
  __int64 v190; // x17
  __int64 v194; // x15
  int8x16_t v196; // q5
  int8x16_t *v198; // x15
  int8x16_t v199; // q5
  int8x16_t v200; // q5
  int8x16_t v201; // q5
  uint64x2_t v202; // q5
  int8x16_t v203; // q4
  uint64x2_t v204; // q6
  int8x16_t v205; // q3
  int8x16_t v206; // q4
  int8x16_t v207; // q5
  uint64x2_t *v208; // x16
  __int64 nn; // x0
  uint64x2_t v210; // t1
  int8x16_t v211; // q7
  uint64x2_t v212; // q7
  int8x16_t v213; // q4
  int8x16_t v214; // q4
  int8x16_t v215; // q0
  uint64x2_t v216; // q2
  int8x16_t v217; // q0
  int8x16_t v218; // q1
  int8x16_t v219; // q2
  uint64x2_t *v220; // x11
  __int64 v221; // x12
  uint64x2_t v222; // t1
  int8x16_t v223; // q4
  uint64x2_t v224; // q4
  int8x16_t v225; // q1
  int8x16_t v226; // q1
  __int64 v227; // x14
  __int64 v228; // x9
  int8x16_t v229; // q3
  __int8 *v230; // x12
  __int64 v231; // x15
  int8x16_t v232; // q4
  __int64 v233; // x15
  int8x16_t *v234; // x14
  __int64 v235; // x10
  __int64 i1; // x16
  uint64x2_t v245; // q5
  int8x16_t v246; // q4
  uint64x2_t v247; // q6
  int8x16_t v248; // q3
  int8x16_t v249; // q4
  int8x16_t v250; // q5
  uint64x2_t *v251; // x10
  __int64 i2; // x14
  uint64x2_t v253; // t1
  int8x16_t v254; // q7
  uint64x2_t v255; // q7
  int8x16_t v256; // q4
  int8x16_t v257; // q4
  __int64 v258; // x12
  __int64 v259; // x10
  int8x16_t v260; // q3
  __int64 v261; // x13
  int8x16_t v262; // q4
  __int64 v263; // x13
  int8x16_t *v264; // x12
  __int64 v265; // x9
  char v266; // w15
  char v267; // w14
  __int64 i3; // x15
  int8x16_t v277; // q4
  uint64x2_t v278; // q3
  uint64x2_t v279; // q4
  uint64x2_t v280; // q6
  int8x16_t v281; // q7
  int8x16_t v282; // q16
  int8x16_t v283; // q5
  uint64x2_t v284; // q5
  int8x16_t v285; // q3
  int8x16_t v286; // q4
  int8x16_t v287; // q3
  int8x16_t v288; // q3
  __int64 v289; // x9
  int8x16_t v290; // q3
  __int64 v291; // x26
  int8x16_t v292; // q4
  __int64 i4; // x8
  int8x16_t v302; // q4
  uint64x2_t v303; // q5
  int8x16_t v304; // q4
  uint64x2_t v305; // q3
  int8x16_t v306; // q4
  int8x16_t v307; // q6
  int8x16_t v308; // q4
  int8x16_t v309; // q4
  int64x2_t v310; // q0
  int8x16_t v311; // q1
  __int64 i5; // x8
  int8x16_t v318; // q1
  int8x16_t v319; // q3
  unsigned __int64 v322; // x25
  __int64 v323; // x3
  int8x16_t v324; // q0
  __int64 i6; // x8
  int8x16_t v334; // q1
  int8x16_t v335; // [xsp+0h] [xbp-150h]
  int8x16_t v336; // [xsp+10h] [xbp-140h]
  int8x16_t v337[7]; // [xsp+20h] [xbp-130h] BYREF
  int8x16_t __dst; // [xsp+90h] [xbp-C0h] BYREF
  int8x16_t v339; // [xsp+A0h] [xbp-B0h]
  int8x16_t v340; // [xsp+B0h] [xbp-A0h]
  int8x16_t v341; // [xsp+C0h] [xbp-90h]
  int8x16_t v342; // [xsp+D0h] [xbp-80h]
  int8x16_t v343; // [xsp+E0h] [xbp-70h]

  if ( a3 )
    *a3 = 0;
  if ( a5 > 0xFFFFFFFFFFFFFF3FLL
    || a7 > 0xFFFFFFFFFFFFFF3FLL
    || (a7 + 15) >> 4 > a7
    || a5 > 0xFFFFFFFD0LL
    || (a5 + 15) >> 4 > a5 )
  {
    a2->i64[0] = 0xD0D0D0D0D0D0D0D0LL;
    a2->i64[1] = 0xD0D0D0D0D0D0D0D0LL;
    bzero(a1, a5);
    return 0xFFFFFFFFLL;
  }
  else
  {
    v337[0] = 0u;
    _Q20.i64[0] = *(_QWORD *)a9;
    _Q20.i32[2] = *(_DWORD *)(a9 + 8);
    _Q20.i32[3] = 0x2000000;
    if ( a6 )
    {
      if ( a7 )
      {
        v336 = _Q20;
        sub_100409520(a10, v337, a6, a7 & 0xFFFFFFFFFFFFFFF0LL);
        _Q20 = v336;
        if ( (a7 & 0xF) != 0 )
        {
          __dst = 0u;
          __memcpy_chk(&__dst, a6 + a7 - (a7 & 0xF), a7 & 0xF, 16);
          sub_100409520(a10, v337, &__dst, 16);
          _Q20 = v336;
        }
      }
    }
    v55 = vrev64q_s8(_Q20);
    v56 = (int64x2_t)vextq_s8(v55, v55, 8u);
    if ( a5 < 0xC0 )
    {
      v80 = 0;
    }
    else
    {
      for ( i = 0; i != 6; ++i )
      {
        v58 = vrev64q_s8((int8x16_t)v56);
        v337[i + 1] = vextq_s8(v58, v58, 8u);
        v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
      }
      v59 = 0;
      _Q1 = *a10;
      do
      {
        __asm
        {
          AESE            V2.16B, V1.16B
          AESMC           V2.16B, V2.16B
        }
        *(int8x16_t *)((char *)&__dst + v59) = _Q2;
        v59 += 16;
      }
      while ( v59 != 96 );
      for ( j = 1; j != 13; ++j )
      {
        v68 = 0;
        _Q1 = a10[j];
        do
        {
          __asm
          {
            AESE            V2.16B, V1.16B
            AESMC           V2.16B, V2.16B
          }
          *(int8x16_t *)((char *)&__dst + v68) = _Q2;
          v68 += 16;
        }
        while ( v68 != 96 );
      }
      v72 = 0;
      _Q1 = a10[13];
      v74 = (int8x16_t)a10[14];
      do
      {
        __asm { AESE            V3.16B, V1.16B }
        *(int8x16_t *)((char *)&__dst + v72) = veorq_s8(veorq_s8(v74, *(int8x16_t *)(a4 + v72)), _Q3);
        v72 += 16;
      }
      while ( v72 != 96 );
      v76 = v341;
      a1[2] = v340;
      a1[3] = v76;
      v77 = v343;
      a1[4] = v342;
      a1[5] = v77;
      v78 = v339;
      *a1 = __dst;
      a1[1] = v78;
      if ( a5 > 0x11F )
      {
        v82 = a4 + 96;
        v83 = a1 + 1;
        v79 = v337[0];
        v84 = a4 + 192;
        v85 = a1 + 6;
        v86 = 96;
        v87 = 288;
        do
        {
          v88 = 0;
          v80 = v87;
          do
          {
            v89 = vrev64q_s8((int8x16_t)v56);
            v337[v88 + 1] = vextq_s8(v89, v89, 8u);
            v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
            ++v88;
          }
          while ( v88 != 6 );
          v90 = 0;
          _Q4 = *a10;
          do
          {
            __asm
            {
              AESE            V5.16B, V4.16B
              AESMC           V5.16B, V5.16B
            }
            *(int8x16_t *)((char *)&__dst + v90) = _Q5;
            v90 += 16;
          }
          while ( v90 != 96 );
          for ( k = 1; k != 13; ++k )
          {
            v95 = 0;
            _Q4 = a10[k];
            do
            {
              __asm
              {
                AESE            V5.16B, V4.16B
                AESMC           V5.16B, V5.16B
              }
              *(int8x16_t *)((char *)&__dst + v95) = _Q5;
              v95 += 16;
            }
            while ( v95 != 96 );
          }
          v99 = 0;
          _Q4 = a10[13];
          v101 = (int8x16_t)a10[14];
          do
          {
            __asm { AESE            V6.16B, V4.16B }
            *(int8x16_t *)((char *)&__dst + v99) = veorq_s8(veorq_s8(v101, *(int8x16_t *)(v82 + v99)), _Q6);
            v99 += 16;
          }
          while ( v99 != 96 );
          v103 = (int8x16_t *)((char *)a1 + v86);
          v104 = v341;
          v103[2] = v340;
          v103[3] = v104;
          v105 = v343;
          v103[4] = v342;
          v103[5] = v105;
          v106 = v339;
          *v103 = __dst;
          v103[1] = v106;
          v107 = (uint64x2_t)a10[26];
          v108 = vrev64q_s8(v103[-6]);
          v109 = (uint64x2_t)veorq_s8(v79, vextq_s8(v108, v108, 8u));
          v110 = (int8x16_t)vmull_high_p64(v109, v107);
          v111 = (int8x16_t)vmull_p64(v109.u64[0], v107.u64[0]);
          v112 = veorq_s8(
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v109.i64[0], 0), v107),
                   (int8x16_t)vmull_high_p64(v109, (uint64x2_t)vdupq_lane_s64(v107.i64[0], 0)));
          v113 = v83;
          for ( m = 25; m != 20; --m )
          {
            v115 = (uint64x2_t)a10[m];
            v116 = *v113++;
            v117 = vrev64q_s8(v116);
            v118 = (uint64x2_t)vextq_s8(v117, v117, 8u);
            v110 = veorq_s8(v110, (int8x16_t)vmull_high_p64(v118, v115));
            v111 = veorq_s8(v111, (int8x16_t)vmull_p64(v118.u64[0], v115.u64[0]));
            v112 = veorq_s8(
                     veorq_s8(v112, (int8x16_t)vmull_high_p64(v118, (uint64x2_t)vdupq_lane_s64(v115.i64[0], 0))),
                     (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v118.i64[0], 0), v115));
          }
          for ( n = 0; n != 6; ++n )
          {
            v120 = vrev64q_s8((int8x16_t)v56);
            v337[n + 1] = vextq_s8(v120, v120, 8u);
            v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
          }
          v121 = 0;
          _Q6 = *a10;
          do
          {
            __asm
            {
              AESE            V7.16B, V6.16B
              AESMC           V7.16B, V7.16B
            }
            *(int8x16_t *)((char *)&__dst + v121) = _Q7;
            v121 += 16;
          }
          while ( v121 != 96 );
          for ( ii = 1; ii != 13; ++ii )
          {
            v126 = 0;
            _Q6 = a10[ii];
            do
            {
              __asm
              {
                AESE            V7.16B, V6.16B
                AESMC           V7.16B, V7.16B
              }
              *(int8x16_t *)((char *)&__dst + v126) = _Q7;
              v126 += 16;
            }
            while ( v126 != 96 );
          }
          v130 = 0;
          _Q6 = a10[13];
          v132 = (int8x16_t)a10[14];
          do
          {
            __asm { AESE            V16.16B, V6.16B }
            *(int8x16_t *)((char *)&__dst + v130) = veorq_s8(veorq_s8(v132, *(int8x16_t *)(v84 + v130)), _Q16);
            v130 += 16;
          }
          while ( v130 != 96 );
          v134 = 0;
          v135 = v341;
          v103[8] = v340;
          v103[9] = v135;
          v136 = v343;
          v103[10] = v342;
          v103[11] = v136;
          v137 = v339;
          v138 = (uint64x2_t *)(a10 + 20);
          v103[6] = __dst;
          v103[7] = v137;
          do
          {
            v139 = *v138--;
            v140 = vrev64q_s8(v85[v134]);
            v141 = (uint64x2_t)vextq_s8(v140, v140, 8u);
            v110 = veorq_s8(v110, (int8x16_t)vmull_high_p64(v141, v139));
            v111 = veorq_s8(v111, (int8x16_t)vmull_p64(v141.u64[0], v139.u64[0]));
            v112 = veorq_s8(
                     veorq_s8(v112, (int8x16_t)vmull_high_p64(v141, (uint64x2_t)vdupq_lane_s64(v139.i64[0], 0))),
                     (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v141.i64[0], 0), v139));
            ++v134;
          }
          while ( v134 != 6 );
          v142 = veorq_s8(v111, vextq_s8((int8x16_t)0LL, v112, 8u));
          v143 = veorq_s8(vextq_s8(v142, v142, 8u), (int8x16_t)vmull_p64(v142.u64[0], 0xC200000000000000LL));
          v87 = v80 + 192;
          v82 += 192;
          v83 += 12;
          v79 = veorq_s8(
                  veorq_s8(vextq_s8(v143, v143, 8u), vextq_s8(v112, (int8x16_t)0LL, 8u)),
                  veorq_s8((int8x16_t)vmull_p64(v143.u64[0], 0xC200000000000000LL), v110));
          v84 += 192;
          v85 += 12;
          v86 = v80;
        }
        while ( v80 + 192 <= a5 );
      }
      else
      {
        v79 = v337[0];
        v80 = 96;
      }
      v144 = (uint64x2_t)a10[20];
      v145 = vrev64q_s8(*(int8x16_t *)((char *)a1 + v80 - 96));
      v146 = (uint64x2_t)veorq_s8(v79, vextq_s8(v145, v145, 8u));
      v147 = (int8x16_t)vmull_high_p64(v146, v144);
      v148 = (int8x16_t)vmull_p64(v146.u64[0], v144.u64[0]);
      v149 = veorq_s8(
               (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v146.i64[0], 0), v144),
               (int8x16_t)vmull_high_p64(v146, (uint64x2_t)vdupq_lane_s64(v144.i64[0], 0)));
      v150 = (uint64x2_t *)(a10 + 19);
      v151 = -80;
      do
      {
        v152 = *v150--;
        v153 = vrev64q_s8(*(int8x16_t *)((char *)a1 + v80 + v151));
        v154 = (uint64x2_t)vextq_s8(v153, v153, 8u);
        v147 = veorq_s8(v147, (int8x16_t)vmull_high_p64(v154, v152));
        v148 = veorq_s8(v148, (int8x16_t)vmull_p64(v154.u64[0], v152.u64[0]));
        v149 = veorq_s8(
                 veorq_s8(v149, (int8x16_t)vmull_high_p64(v154, (uint64x2_t)vdupq_lane_s64(v152.i64[0], 0))),
                 (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v154.i64[0], 0), v152));
        v151 += 16;
      }
      while ( v151 );
      v155 = veorq_s8(v148, vextq_s8((int8x16_t)0, v149, 8u));
      v156 = veorq_s8(vextq_s8(v155, v155, 8u), (int8x16_t)vmull_p64(v155.u64[0], 0xC200000000000000LL));
      v337[0] = veorq_s8(
                  veorq_s8(vextq_s8(v156, v156, 8u), vextq_s8(v149, (int8x16_t)0, 8u)),
                  veorq_s8((int8x16_t)vmull_p64(v156.u64[0], 0xC200000000000000LL), v147));
    }
    if ( a5 - v80 < 0x60 )
    {
      v176 = v80;
    }
    else
    {
      for ( jj = 0; jj != 6; ++jj )
      {
        v158 = vrev64q_s8((int8x16_t)v56);
        v337[jj + 1] = vextq_s8(v158, v158, 8u);
        v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
      }
      v159 = 0;
      _Q1 = *a10;
      do
      {
        __asm
        {
          AESE            V2.16B, V1.16B
          AESMC           V2.16B, V2.16B
        }
        *(int8x16_t *)((char *)&__dst + v159) = _Q2;
        v159 += 16;
      }
      while ( v159 != 96 );
      for ( kk = 1; kk != 13; ++kk )
      {
        v164 = 0;
        _Q1 = a10[kk];
        do
        {
          __asm
          {
            AESE            V2.16B, V1.16B
            AESMC           V2.16B, V2.16B
          }
          *(int8x16_t *)((char *)&__dst + v164) = _Q2;
          v164 += 16;
        }
        while ( v164 != 96 );
      }
      v168 = 0;
      _Q1 = a10[13];
      v170 = (int8x16_t)a10[14];
      do
      {
        __asm { AESE            V3.16B, V1.16B }
        *(int8x16_t *)((char *)&__dst + v168) = veorq_s8(veorq_s8(v170, *(int8x16_t *)(a4 + v80 + v168)), _Q3);
        v168 += 16;
      }
      while ( v168 != 96 );
      v172 = (int8x16_t *)((char *)a1 + v80);
      v173 = v341;
      v172[2] = v340;
      v172[3] = v173;
      v174 = v343;
      v172[4] = v342;
      v172[5] = v174;
      v175 = v339;
      v176 = v80 + 96;
      v177 = v80 + 192;
      *v172 = __dst;
      v172[1] = v175;
      if ( v80 + 192 <= a5 )
      {
        v178 = v337[0];
        v181 = a4 + v176;
        v182 = v176;
        do
        {
          v183 = 0;
          v176 = v177;
          do
          {
            v184 = vrev64q_s8((int8x16_t)v56);
            v337[v183 + 1] = vextq_s8(v184, v184, 8u);
            v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
            ++v183;
          }
          while ( v183 != 6 );
          v185 = 0;
          _Q4 = *a10;
          do
          {
            __asm
            {
              AESE            V5.16B, V4.16B
              AESMC           V5.16B, V5.16B
            }
            *(int8x16_t *)((char *)&__dst + v185) = _Q5;
            v185 += 16;
          }
          while ( v185 != 96 );
          for ( mm = 1; mm != 13; ++mm )
          {
            v190 = 0;
            _Q4 = a10[mm];
            do
            {
              __asm
              {
                AESE            V5.16B, V4.16B
                AESMC           V5.16B, V5.16B
              }
              *(int8x16_t *)((char *)&__dst + v190) = _Q5;
              v190 += 16;
            }
            while ( v190 != 96 );
          }
          v194 = 0;
          _Q4 = a10[13];
          v196 = (int8x16_t)a10[14];
          do
          {
            __asm { AESE            V6.16B, V4.16B }
            *(int8x16_t *)((char *)&__dst + v194) = veorq_s8(veorq_s8(v196, *(int8x16_t *)(v181 + v194)), _Q6);
            v194 += 16;
          }
          while ( v194 != 96 );
          v198 = (int8x16_t *)((char *)a1 + v182);
          v199 = v341;
          v198[2] = v340;
          v198[3] = v199;
          v200 = v343;
          v198[4] = v342;
          v198[5] = v200;
          v201 = v339;
          *v198 = __dst;
          v198[1] = v201;
          v202 = (uint64x2_t)a10[20];
          v203 = vrev64q_s8(*(int8x16_t *)((char *)a1 + v182 - 96));
          v204 = (uint64x2_t)veorq_s8(v178, vextq_s8(v203, v203, 8u));
          v179 = *((_QWORD *)a10 + 41);
          v205 = (int8x16_t)vmull_high_p64(v204, v202);
          v206 = (int8x16_t)vmull_p64(v204.u64[0], v202.u64[0]);
          v180 = *((_QWORD *)a10 + 40);
          v207 = veorq_s8(
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v204.i64[0], 0), v202),
                   (int8x16_t)vmull_high_p64(v204, (uint64x2_t)vdupq_lane_s64(v202.i64[0], 0)));
          v208 = (uint64x2_t *)(a10 + 19);
          for ( nn = 1; nn != 6; ++nn )
          {
            v210 = *v208--;
            v211 = vrev64q_s8(v172[nn]);
            v212 = (uint64x2_t)vextq_s8(v211, v211, 8u);
            v205 = veorq_s8(v205, (int8x16_t)vmull_high_p64(v212, v210));
            v206 = veorq_s8(v206, (int8x16_t)vmull_p64(v212.u64[0], v210.u64[0]));
            v207 = veorq_s8(
                     veorq_s8(v207, (int8x16_t)vmull_high_p64(v212, (uint64x2_t)vdupq_lane_s64(v210.i64[0], 0))),
                     (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v212.i64[0], 0), v210));
          }
          v213 = veorq_s8(v206, vextq_s8((int8x16_t)0LL, v207, 8u));
          v214 = veorq_s8(vextq_s8(v213, v213, 8u), (int8x16_t)vmull_p64(v213.u64[0], 0xC200000000000000LL));
          v177 = v176 + 96;
          v178 = veorq_s8(
                   veorq_s8(vextq_s8(v214, v214, 8u), vextq_s8(v207, (int8x16_t)0LL, 8u)),
                   veorq_s8((int8x16_t)vmull_p64(v214.u64[0], 0xC200000000000000LL), v205));
          v181 += 96;
          v172 += 6;
          v182 = v176;
        }
        while ( v176 + 96 <= a5 );
      }
      else
      {
        v178 = v337[0];
        v179 = *((_QWORD *)a10 + 41);
        v180 = *((_QWORD *)a10 + 40);
      }
      v215 = vrev64q_s8(*(int8x16_t *)((char *)a1 + v176 - 96));
      v216 = (uint64x2_t)veorq_s8(v178, vextq_s8(v215, v215, 8u));
      v217 = (int8x16_t)vmull_high_p64(v216, (uint64x2_t)vdupq_n_s64(v179));
      v218 = (int8x16_t)vmull_p64(v216.u64[0], v180);
      v219 = veorq_s8(
               (int8x16_t)vmull_p64(v216.u64[0], v179),
               (int8x16_t)vmull_high_p64(v216, (uint64x2_t)vdupq_n_s64(v180)));
      v220 = (uint64x2_t *)(a10 + 19);
      v221 = -80;
      do
      {
        v222 = *v220--;
        v223 = vrev64q_s8(*(int8x16_t *)((char *)a1 + v176 + v221));
        v224 = (uint64x2_t)vextq_s8(v223, v223, 8u);
        v217 = veorq_s8(v217, (int8x16_t)vmull_high_p64(v224, v222));
        v218 = veorq_s8(v218, (int8x16_t)vmull_p64(v224.u64[0], v222.u64[0]));
        v219 = veorq_s8(
                 veorq_s8(v219, (int8x16_t)vmull_high_p64(v224, (uint64x2_t)vdupq_lane_s64(v222.i64[0], 0))),
                 (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v224.i64[0], 0), v222));
        v221 += 16;
      }
      while ( v221 );
      v225 = veorq_s8(v218, vextq_s8((int8x16_t)0, v219, 8u));
      v226 = veorq_s8(vextq_s8(v225, v225, 8u), (int8x16_t)vmull_p64(v225.u64[0], 0xC200000000000000LL));
      v337[0] = veorq_s8(
                  veorq_s8(vextq_s8(v226, v226, 8u), vextq_s8(v219, (int8x16_t)0, 8u)),
                  veorq_s8((int8x16_t)vmull_p64(v226.u64[0], 0xC200000000000000LL), v217));
    }
    v227 = v176 + 64;
    if ( v176 + 64 <= a5 )
    {
      v229 = v337[0];
      v230 = &a1->i8[v176];
      do
      {
        v231 = 0;
        v228 = v227;
        do
        {
          v232 = vrev64q_s8((int8x16_t)v56);
          v337[v231 + 1] = vextq_s8(v232, v232, 8u);
          v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
          ++v231;
        }
        while ( v231 != 4 );
        v233 = 0;
        v234 = (int8x16_t *)((char *)a1 + v176);
        v235 = a4 + v176;
        do
        {
          _Q5 = v337[v233 + 1];
          __asm
          {
            AESE            V4.16B, V5.16B
            AESMC           V4.16B, V4.16B
          }
          for ( i1 = 1; i1 != 13; ++i1 )
          {
            _Q5 = a10[i1];
            __asm
            {
              AESE            V4.16B, V5.16B
              AESMC           V4.16B, V4.16B
            }
          }
          _Q5 = a10[13];
          __asm { AESE            V4.16B, V5.16B }
          v234[v233] = veorq_s8(veorq_s8(*((int8x16_t *)a10 + 14), *(int8x16_t *)(v235 + 16 * v233)), _Q4);
          ++v233;
        }
        while ( v233 != 4 );
        v245 = (uint64x2_t)a10[18];
        v246 = vrev64q_s8(*v234);
        v247 = (uint64x2_t)veorq_s8(v229, vextq_s8(v246, v246, 8u));
        v248 = (int8x16_t)vmull_high_p64(v247, v245);
        v249 = (int8x16_t)vmull_p64(v247.u64[0], v245.u64[0]);
        v250 = veorq_s8(
                 (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v247.i64[0], 0), v245),
                 (int8x16_t)vmull_high_p64(v247, (uint64x2_t)vdupq_lane_s64(v245.i64[0], 0)));
        v251 = (uint64x2_t *)(a10 + 17);
        for ( i2 = 16; i2 != 64; i2 += 16 )
        {
          v253 = *v251--;
          v254 = vrev64q_s8(*(int8x16_t *)&v230[i2]);
          v255 = (uint64x2_t)vextq_s8(v254, v254, 8u);
          v248 = veorq_s8(v248, (int8x16_t)vmull_high_p64(v255, v253));
          v249 = veorq_s8(v249, (int8x16_t)vmull_p64(v255.u64[0], v253.u64[0]));
          v250 = veorq_s8(
                   veorq_s8(v250, (int8x16_t)vmull_high_p64(v255, (uint64x2_t)vdupq_lane_s64(v253.i64[0], 0))),
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v255.i64[0], 0), v253));
        }
        v256 = veorq_s8(v249, vextq_s8((int8x16_t)0LL, v250, 8u));
        v257 = veorq_s8(vextq_s8(v256, v256, 8u), (int8x16_t)vmull_p64(v256.u64[0], 0xC200000000000000LL));
        v229 = veorq_s8(
                 veorq_s8(vextq_s8(v257, v257, 8u), vextq_s8(v250, (int8x16_t)0LL, 8u)),
                 veorq_s8((int8x16_t)vmull_p64(v257.u64[0], 0xC200000000000000LL), v248));
        v227 = v228 + 64;
        v230 += 64;
        v176 = v228;
      }
      while ( v228 + 64 <= a5 );
      v337[0] = v229;
    }
    else
    {
      v228 = v176;
    }
    v258 = v228 + 32;
    if ( v228 + 32 <= a5 )
    {
      v260 = v337[0];
      do
      {
        v261 = 0;
        v259 = v258;
        do
        {
          v262 = vrev64q_s8((int8x16_t)v56);
          v337[v261 + 1] = vextq_s8(v262, v262, 8u);
          v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
          ++v261;
        }
        while ( v261 != 2 );
        v263 = 0;
        v264 = (int8x16_t *)((char *)a1 + v228);
        v265 = a4 + v228;
        v266 = 1;
        do
        {
          v267 = v266;
          _Q5 = v337[v263 + 1];
          __asm
          {
            AESE            V4.16B, V5.16B
            AESMC           V4.16B, V4.16B
          }
          for ( i3 = 1; i3 != 13; ++i3 )
          {
            _Q5 = a10[i3];
            __asm
            {
              AESE            V4.16B, V5.16B
              AESMC           V4.16B, V4.16B
            }
          }
          v266 = 0;
          _Q5 = a10[13];
          __asm { AESE            V4.16B, V5.16B }
          v264[v263] = veorq_s8(veorq_s8(*((int8x16_t *)a10 + 14), *(int8x16_t *)(v265 + v263 * 16)), _Q4);
          v263 = 1;
        }
        while ( (v267 & 1) != 0 );
        v277 = vrev64q_s8(*v264);
        v278 = (uint64x2_t)veorq_s8(v260, vextq_s8(v277, v277, 8u));
        v280 = (uint64x2_t)a10[15];
        v279 = (uint64x2_t)a10[16];
        v281 = (int8x16_t)vmull_high_p64(v278, v279);
        v282 = (int8x16_t)vmull_p64(v278.u64[0], v279.u64[0]);
        v283 = vrev64q_s8(v264[1]);
        v284 = (uint64x2_t)vextq_s8(v283, v283, 8u);
        v285 = veorq_s8(
                 (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v278.i64[0], 0), v279),
                 veorq_s8(
                   veorq_s8(
                     (int8x16_t)vmull_high_p64(v278, (uint64x2_t)vdupq_lane_s64(v279.i64[0], 0)),
                     (int8x16_t)vmull_high_p64(v284, (uint64x2_t)vdupq_lane_s64(v280.i64[0], 0))),
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v284.i64[0], 0), v280)));
        v286 = vextq_s8(v285, (int8x16_t)0LL, 8u);
        v287 = veorq_s8(
                 veorq_s8((int8x16_t)vmull_p64(v284.u64[0], v280.u64[0]), v282),
                 vextq_s8((int8x16_t)0LL, v285, 8u));
        v288 = veorq_s8(vextq_s8(v287, v287, 8u), (int8x16_t)vmull_p64(v287.u64[0], 0xC200000000000000LL));
        v260 = veorq_s8(
                 veorq_s8(
                   vextq_s8(v288, v288, 8u),
                   veorq_s8(veorq_s8((int8x16_t)vmull_high_p64(v284, v280), v281), v286)),
                 (int8x16_t)vmull_p64(v288.u64[0], 0xC200000000000000LL));
        v258 = v259 + 32;
        v228 = v259;
      }
      while ( v259 + 32 <= a5 );
      v337[0] = v260;
    }
    else
    {
      v259 = v228;
    }
    v289 = v259 + 16;
    if ( v259 + 16 >= a5 )
    {
      v291 = v259;
    }
    else
    {
      v290 = v337[0];
      do
      {
        v291 = v289;
        v292 = vrev64q_s8((int8x16_t)v56);
        _Q5 = vextq_s8(v292, v292, 8u);
        __asm
        {
          AESE            V4.16B, V5.16B
          AESMC           V4.16B, V4.16B
        }
        for ( i4 = 1; i4 != 13; ++i4 )
        {
          _Q5 = a10[i4];
          __asm
          {
            AESE            V4.16B, V5.16B
            AESMC           V4.16B, V4.16B
          }
        }
        _Q5 = a10[13];
        __asm { AESE            V4.16B, V5.16B }
        v302 = veorq_s8(veorq_s8(*((int8x16_t *)a10 + 14), *(int8x16_t *)(a4 + v259)), _Q4);
        *(int8x16_t *)((char *)a1 + v259) = v302;
        v303 = (uint64x2_t)a10[15];
        v304 = vrev64q_s8(v302);
        v305 = (uint64x2_t)veorq_s8(v290, vextq_s8(v304, v304, 8u));
        v306 = veorq_s8(
                 (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v305.i64[0], 0), v303),
                 (int8x16_t)vmull_high_p64(v305, (uint64x2_t)vdupq_lane_s64(v303.i64[0], 0)));
        v307 = vextq_s8(v306, (int8x16_t)0LL, 8u);
        v308 = veorq_s8(vextq_s8((int8x16_t)0LL, v306, 8u), (int8x16_t)vmull_p64(v305.u64[0], v303.u64[0]));
        v309 = veorq_s8(vextq_s8(v308, v308, 8u), (int8x16_t)vmull_p64(v308.u64[0], 0xC200000000000000LL));
        v290 = veorq_s8(
                 veorq_s8(vextq_s8(v309, v309, 8u), veorq_s8(v307, (int8x16_t)vmull_high_p64(v305, v303))),
                 (int8x16_t)vmull_p64(v309.u64[0], 0xC200000000000000LL));
        v56 = vaddq_s64(v56, (int64x2_t)xmmword_100560E60);
        v289 += 16;
        v259 = v291;
      }
      while ( v291 + 16 < a5 );
      v337[0] = v290;
    }
    v310.i64[0] = a5;
    v310.i64[1] = a7;
    v311 = (int8x16_t)vshlq_n_s64(v310, 3u);
    _Q20.i32[3] = 0x1000000;
    __asm
    {
      AESE            V0.16B, V20.16B
      AESMC           V0.16B, V0.16B
    }
    for ( i5 = 1; i5 != 13; ++i5 )
    {
      _Q2 = a10[i5];
      __asm
      {
        AESE            V0.16B, V2.16B
        AESMC           V0.16B, V0.16B
      }
    }
    v318 = vrev64q_s8(v311);
    v319 = vextq_s8(v318, v318, 8u);
    _Q1 = a10[13];
    __asm { AESE            V0.16B, V1.16B }
    *a2 = veorq_s8(*((int8x16_t *)a10 + 14), _Q0);
    v322 = a5 - v291;
    if ( a5 == v291 )
    {
      __dst = v319;
      v323 = 16;
    }
    else
    {
      v335 = v319;
      v336 = (int8x16_t)v56;
      memcpy(&__dst, (const void *)(a4 + v291), a5 - v291);
      v339 = v335;
      v324 = vrev64q_s8(v336);
      _Q1 = vextq_s8(v324, v324, 8u);
      __asm
      {
        AESE            V0.16B, V1.16B
        AESMC           V0.16B, V0.16B
      }
      for ( i6 = 1; i6 != 13; ++i6 )
      {
        _Q1 = a10[i6];
        __asm
        {
          AESE            V0.16B, V1.16B
          AESMC           V0.16B, V0.16B
        }
      }
      _Q1 = a10[13];
      __asm { AESE            V0.16B, V1.16B }
      __dst = veorq_s8(veorq_s8(*((int8x16_t *)a10 + 14), __dst), _Q0);
      if ( v322 <= 0xF )
        bzero(&__dst.i8[v322], v291 - a5 + 16);
      memcpy(&a1->i8[v291], &__dst, a5 - v291);
      v323 = 32;
    }
    sub_100409520(a10, v337, &__dst, v323);
    v334 = vrev64q_s8(v337[0]);
    *a2 = veorq_s8(*a2, vextq_s8(v334, v334, 8u));
    result = 0;
    if ( a3 )
      *a3 = 16;
  }
  return result;
}
