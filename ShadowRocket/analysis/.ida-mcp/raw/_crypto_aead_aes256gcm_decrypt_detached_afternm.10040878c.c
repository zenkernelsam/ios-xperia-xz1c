// _crypto_aead_aes256gcm_decrypt_detached_afternm @ 0x10040878c
__int64 __fastcall crypto_aead_aes256gcm_decrypt_detached_afternm(
        char *a1,
        __int64 a2,
        int8x16_t *a3,
        size_t a4,
        __int64 a5,
        __int64 a6,
        unsigned __int64 a7,
        __int64 a8,
        int8x16_t a21,
        int8x16_t a22,
        int8x16_t a23,
        int8x16_t a34,
        int8x16_t a35,
        int8x16_t *a9,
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
        __int128 a36,
        __int128 a37,
        __int128 a38,
        __int128 a39,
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
        int8x16_t *a54)
{
  __int64 v59; // x26
  int8x16_t v61; // q21
  int8x16_t v62; // q0
  int64x2_t v63; // q22
  __int64 v64; // x9
  int8x16_t v65; // q0
  int64x2_t v66; // q0
  int8x16_t v67; // q0
  __int64 i3; // x8
  int8x16_t v79; // q0
  int8x16_t v81; // q2
  int8x16_t v83; // q0
  __int64 v84; // x14
  int8x16_t v85; // q3
  int8x16_t *v86; // x10
  __int64 v87; // x15
  int8x16_t *v88; // x13
  __int64 v89; // x16
  int8x16_t v90; // q4
  uint64x2_t v91; // q5
  int8x16_t v92; // q4
  uint64x2_t v93; // q6
  int8x16_t v94; // q3
  int8x16_t v95; // q4
  int8x16_t v96; // q5
  int8x16_t *v97; // x15
  __int64 i; // x16
  uint64x2_t v99; // q6
  int8x16_t v100; // t1
  int8x16_t v101; // q7
  uint64x2_t v102; // q7
  __int64 v103; // x15
  __int64 j; // x15
  __int64 v108; // x16
  __int64 v112; // x15
  int8x16_t v114; // q7
  __int64 v116; // x15
  char *v117; // x16
  __int128 v118; // q7
  __int128 v119; // q7
  int8x16_t v120; // q7
  int8x16_t v121; // q6
  __int64 v122; // x14
  __int64 v123; // x15
  __int64 k; // x16
  uint64x2_t v125; // q6
  int8x16_t v126; // q7
  uint64x2_t v127; // q7
  __int64 v128; // x15
  int8x16_t v129; // q4
  int8x16_t v130; // q4
  __int64 m; // x15
  __int64 v135; // x16
  __int64 v139; // x15
  int8x16_t v141; // q5
  char *v143; // x14
  __int128 v144; // q5
  __int128 v145; // q5
  int8x16_t v146; // q5
  __int64 v147; // x15
  __int64 v148; // x10
  int8x16_t v149; // q3
  __int8 *v150; // x12
  __int64 v151; // x16
  int8x16_t v152; // q4
  uint64x2_t v153; // q5
  int8x16_t v154; // q4
  uint64x2_t v155; // q6
  int8x16_t v156; // q3
  int8x16_t v157; // q4
  int8x16_t v158; // q5
  int8x16_t *v159; // x15
  __int64 n; // x16
  uint64x2_t v161; // q6
  int8x16_t v162; // q7
  uint64x2_t v163; // q7
  __int64 v164; // x15
  int8x16_t v165; // q4
  int8x16_t v166; // q4
  int8x16_t v167; // q4
  __int64 ii; // x15
  __int64 v172; // x16
  __int64 v176; // x15
  int8x16_t v178; // q6
  char *v180; // x15
  __int128 v181; // q5
  __int128 v182; // q5
  int8x16_t v183; // q5
  __int64 v184; // x13
  __int64 v185; // x9
  int8x16_t v186; // q3
  __int64 v187; // x14
  int8x16_t v188; // q4
  uint64x2_t v189; // q5
  int8x16_t v190; // q4
  uint64x2_t v191; // q6
  int8x16_t v192; // q3
  int8x16_t v193; // q4
  int8x16_t v194; // q5
  int8x16_t *v195; // x14
  __int64 jj; // x15
  uint64x2_t v197; // q6
  int8x16_t v198; // q7
  uint64x2_t v199; // q7
  __int64 v200; // x14
  int8x16_t v201; // q4
  int8x16_t v202; // q4
  int8x16_t v203; // q4
  __int64 kk; // x16
  __int64 v213; // x11
  int8x16_t v214; // q3
  __int64 v215; // x12
  __int64 v216; // x13
  int8x16_t v217; // q4
  __int64 v218; // x12
  __int8 *v219; // x11
  int8x16_t v220; // q4
  uint64x2_t v221; // q3
  uint64x2_t v222; // q4
  uint64x2_t v223; // q6
  int8x16_t v224; // q7
  int8x16_t v225; // q16
  int8x16_t v226; // q5
  uint64x2_t v227; // q5
  int8x16_t v228; // q3
  int8x16_t v229; // q4
  int8x16_t v230; // q3
  int8x16_t v231; // q3
  int8x16_t v232; // q4
  char *v233; // x13
  char v234; // w15
  char v235; // w14
  __int64 mm; // x15
  __int64 v245; // x10
  int8x16_t v246; // q4
  __int64 v247; // x25
  uint64x2_t v248; // q5
  int8x16_t v249; // q3
  int8x16_t v250; // q6
  uint64x2_t v251; // q6
  int8x16_t v252; // q4
  int8x16_t v253; // q7
  int8x16_t v254; // q4
  int8x16_t v255; // q4
  int8x16_t v256; // q6
  int8x16_t v257; // q5
  __int64 nn; // x8
  int64x2_t v267; // q0
  int8x16_t v268; // q0
  __int64 i1; // x8
  int8x16_t v276; // q0
  int8x16_t v277; // q3
  unsigned __int64 v280; // x24
  __int64 i2; // x8
  int8x16_t v290; // q0
  int8x16_t v292; // [xsp+0h] [xbp-1A0h]
  int8x16_t v293; // [xsp+10h] [xbp-190h]
  int8x16_t v294; // [xsp+20h] [xbp-180h]
  int64x2_t v295; // [xsp+30h] [xbp-170h]
  __int128 v296; // [xsp+40h] [xbp-160h]
  int8x16_t v297; // [xsp+50h] [xbp-150h]
  int8x16_t v298; // [xsp+60h] [xbp-140h] BYREF
  int8x16_t v299; // [xsp+70h] [xbp-130h] BYREF
  int8x16_t v300[6]; // [xsp+80h] [xbp-120h] BYREF
  int8x16_t __dst; // [xsp+E0h] [xbp-C0h] BYREF
  int8x16_t v302; // [xsp+F0h] [xbp-B0h]
  __int128 v303; // [xsp+100h] [xbp-A0h]
  __int128 v304; // [xsp+110h] [xbp-90h]
  __int128 v305; // [xsp+120h] [xbp-80h]
  __int128 v306; // [xsp+130h] [xbp-70h]

  v59 = 0xFFFFFFFFLL;
  if ( a1 )
  {
    if ( a4 <= 0xFFFFFFFFFFFFFF3FLL
      && a7 <= 0xFFFFFFFFFFFFFF3FLL
      && (a7 + 15) >> 4 <= a7
      && a4 <= 0xFFFFFFFD0LL
      && (a4 + 15) >> 4 <= a4 )
    {
      v299 = 0u;
      v61.i64[0] = *(_QWORD *)a8;
      v61.i32[2] = *(_DWORD *)(a8 + 8);
      v61.i32[3] = 0x2000000;
      if ( a6 )
      {
        if ( a7 )
        {
          v297 = v61;
          sub_100409520(a9, &v299, a6, a7 & 0xFFFFFFFFFFFFFFF0LL);
          v61 = v297;
          if ( (a7 & 0xF) != 0 )
          {
            __dst = 0u;
            __memcpy_chk(&__dst, a6 + a7 - (a7 & 0xF), a7 & 0xF, 16);
            sub_100409520(a9, &v299, &__dst, 16);
            v61 = v297;
          }
        }
      }
      v62 = vrev64q_s8(v61);
      v63 = (int64x2_t)vextq_s8(v62, v62, 8u);
      if ( a4 >= 0xC0 )
      {
        v84 = 0;
        v85 = v299;
        v86 = a3 + 1;
        v87 = 192;
        v88 = a3;
        do
        {
          v89 = 0;
          v64 = v87;
          do
          {
            v90 = vrev64q_s8((int8x16_t)v63);
            v300[v89] = vextq_s8(v90, v90, 8u);
            v63 = vaddq_s64(v63, (int64x2_t)xmmword_100560E60);
            ++v89;
          }
          while ( v89 != 6 );
          v91 = (uint64x2_t)a9[26];
          v92 = vrev64q_s8(*(int8x16_t *)((char *)a3 + v84));
          v93 = (uint64x2_t)veorq_s8(v85, vextq_s8(v92, v92, 8u));
          v94 = (int8x16_t)vmull_high_p64(v93, v91);
          v95 = (int8x16_t)vmull_p64(v93.u64[0], v91.u64[0]);
          v96 = veorq_s8(
                  (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v93.i64[0], 0), v91),
                  (int8x16_t)vmull_high_p64(v93, (uint64x2_t)vdupq_lane_s64(v91.i64[0], 0)));
          v97 = v86;
          for ( i = 25; i != 20; --i )
          {
            v99 = (uint64x2_t)a9[i];
            v100 = *v97++;
            v101 = vrev64q_s8(v100);
            v102 = (uint64x2_t)vextq_s8(v101, v101, 8u);
            v94 = veorq_s8(v94, (int8x16_t)vmull_high_p64(v102, v99));
            v95 = veorq_s8(v95, (int8x16_t)vmull_p64(v102.u64[0], v99.u64[0]));
            v96 = veorq_s8(
                    veorq_s8(v96, (int8x16_t)vmull_high_p64(v102, (uint64x2_t)vdupq_lane_s64(v99.i64[0], 0))),
                    (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v102.i64[0], 0), v99));
          }
          v103 = 0;
          _Q6 = *a9;
          do
          {
            __asm
            {
              AESE            V7.16B, V6.16B
              AESMC           V7.16B, V7.16B
            }
            *(int8x16_t *)((char *)&__dst + v103) = _Q7;
            v103 += 16;
          }
          while ( v103 != 96 );
          for ( j = 1; j != 13; ++j )
          {
            v108 = 0;
            _Q6 = a9[j];
            do
            {
              __asm
              {
                AESE            V7.16B, V6.16B
                AESMC           V7.16B, V7.16B
              }
              *(int8x16_t *)((char *)&__dst + v108) = _Q7;
              v108 += 16;
            }
            while ( v108 != 96 );
          }
          v112 = 0;
          _Q6 = a9[13];
          v114 = a9[14];
          do
          {
            __asm { AESE            V16.16B, V6.16B }
            *(int8x16_t *)((char *)&__dst + v112 * 16) = veorq_s8(veorq_s8(v114, v88[v112]), _Q16);
            ++v112;
          }
          while ( v112 != 6 );
          v116 = 0;
          v117 = &a1[v84];
          v118 = v304;
          *((_OWORD *)v117 + 2) = v303;
          *((_OWORD *)v117 + 3) = v118;
          v119 = v306;
          *((_OWORD *)v117 + 4) = v305;
          *((_OWORD *)v117 + 5) = v119;
          v120 = v302;
          *(int8x16_t *)v117 = __dst;
          *((int8x16_t *)v117 + 1) = v120;
          do
          {
            v121 = vrev64q_s8((int8x16_t)v63);
            v300[v116] = vextq_s8(v121, v121, 8u);
            v63 = vaddq_s64(v63, (int64x2_t)xmmword_100560E60);
            ++v116;
          }
          while ( v116 != 6 );
          v122 = v84 + 96;
          v123 = 20;
          for ( k = 6; k != 12; ++k )
          {
            v125 = (uint64x2_t)a9[v123];
            v126 = vrev64q_s8(v88[k]);
            v127 = (uint64x2_t)vextq_s8(v126, v126, 8u);
            v94 = veorq_s8(v94, (int8x16_t)vmull_high_p64(v127, v125));
            v95 = veorq_s8(v95, (int8x16_t)vmull_p64(v127.u64[0], v125.u64[0]));
            v96 = veorq_s8(
                    veorq_s8(v96, (int8x16_t)vmull_high_p64(v127, (uint64x2_t)vdupq_lane_s64(v125.i64[0], 0))),
                    (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v127.i64[0], 0), v125));
            --v123;
          }
          v128 = 0;
          v129 = veorq_s8(v95, vextq_s8((int8x16_t)0LL, v96, 8u));
          v130 = veorq_s8(vextq_s8(v129, v129, 8u), (int8x16_t)vmull_p64(v129.u64[0], 0xC200000000000000LL));
          v85 = veorq_s8(
                  veorq_s8(vextq_s8(v130, v130, 8u), vextq_s8(v96, (int8x16_t)0LL, 8u)),
                  veorq_s8((int8x16_t)vmull_p64(v130.u64[0], 0xC200000000000000LL), v94));
          _Q4 = *a9;
          do
          {
            __asm
            {
              AESE            V5.16B, V4.16B
              AESMC           V5.16B, V5.16B
            }
            *(int8x16_t *)((char *)&__dst + v128) = _Q5;
            v128 += 16;
          }
          while ( v128 != 96 );
          for ( m = 1; m != 13; ++m )
          {
            v135 = 0;
            _Q4 = a9[m];
            do
            {
              __asm
              {
                AESE            V5.16B, V4.16B
                AESMC           V5.16B, V5.16B
              }
              *(int8x16_t *)((char *)&__dst + v135) = _Q5;
              v135 += 16;
            }
            while ( v135 != 96 );
          }
          v139 = 0;
          _Q4 = a9[13];
          v141 = a9[14];
          do
          {
            __asm { AESE            V6.16B, V4.16B }
            *(int8x16_t *)((char *)&__dst + v139 * 16) = veorq_s8(veorq_s8(v141, v88[v139 + 6]), _Q6);
            ++v139;
          }
          while ( v139 != 6 );
          v143 = &a1[v122];
          v144 = v304;
          *((_OWORD *)v143 + 2) = v303;
          *((_OWORD *)v143 + 3) = v144;
          v145 = v306;
          *((_OWORD *)v143 + 4) = v305;
          *((_OWORD *)v143 + 5) = v145;
          v146 = v302;
          v87 = v64 + 192;
          v86 += 12;
          v88 += 12;
          *(int8x16_t *)v143 = __dst;
          *((int8x16_t *)v143 + 1) = v146;
          v84 = v64;
        }
        while ( v64 + 192 <= a4 );
        v299 = v85;
      }
      else
      {
        v64 = 0;
      }
      v147 = v64 + 96;
      if ( v64 + 96 <= a4 )
      {
        v149 = v299;
        v150 = &a3->i8[v64];
        do
        {
          v151 = 0;
          v148 = v147;
          do
          {
            v152 = vrev64q_s8((int8x16_t)v63);
            v300[v151] = vextq_s8(v152, v152, 8u);
            v63 = vaddq_s64(v63, (int64x2_t)xmmword_100560E60);
            ++v151;
          }
          while ( v151 != 6 );
          v153 = (uint64x2_t)a9[20];
          v154 = vrev64q_s8(*(int8x16_t *)((char *)a3 + v64));
          v155 = (uint64x2_t)veorq_s8(v149, vextq_s8(v154, v154, 8u));
          v156 = (int8x16_t)vmull_high_p64(v155, v153);
          v157 = (int8x16_t)vmull_p64(v155.u64[0], v153.u64[0]);
          v158 = veorq_s8(
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v155.i64[0], 0), v153),
                   (int8x16_t)vmull_high_p64(v155, (uint64x2_t)vdupq_lane_s64(v153.i64[0], 0)));
          v159 = a3 + 1;
          for ( n = 19; n != 14; --n )
          {
            v161 = (uint64x2_t)a9[n];
            v162 = vrev64q_s8(*(int8x16_t *)((char *)v159 + v64));
            v163 = (uint64x2_t)vextq_s8(v162, v162, 8u);
            v156 = veorq_s8(v156, (int8x16_t)vmull_high_p64(v163, v161));
            v157 = veorq_s8(v157, (int8x16_t)vmull_p64(v163.u64[0], v161.u64[0]));
            v158 = veorq_s8(
                     veorq_s8(v158, (int8x16_t)vmull_high_p64(v163, (uint64x2_t)vdupq_lane_s64(v161.i64[0], 0))),
                     (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v163.i64[0], 0), v161));
            ++v159;
          }
          v164 = 0;
          v165 = veorq_s8(v157, vextq_s8((int8x16_t)0LL, v158, 8u));
          v166 = veorq_s8(vextq_s8(v165, v165, 8u), (int8x16_t)vmull_p64(v165.u64[0], 0xC200000000000000LL));
          v167 = veorq_s8(
                   veorq_s8(vextq_s8(v166, v166, 8u), vextq_s8(v158, (int8x16_t)0LL, 8u)),
                   (int8x16_t)vmull_p64(v166.u64[0], 0xC200000000000000LL));
          _Q5 = *a9;
          do
          {
            __asm
            {
              AESE            V6.16B, V5.16B
              AESMC           V6.16B, V6.16B
            }
            *(int8x16_t *)((char *)&__dst + v164) = _Q6;
            v164 += 16;
          }
          while ( v164 != 96 );
          for ( ii = 1; ii != 13; ++ii )
          {
            v172 = 0;
            _Q5 = a9[ii];
            do
            {
              __asm
              {
                AESE            V6.16B, V5.16B
                AESMC           V6.16B, V6.16B
              }
              *(int8x16_t *)((char *)&__dst + v172) = _Q6;
              v172 += 16;
            }
            while ( v172 != 96 );
          }
          v176 = 0;
          _Q5 = a9[13];
          v178 = a9[14];
          do
          {
            __asm { AESE            V7.16B, V5.16B }
            *(int8x16_t *)((char *)&__dst + v176) = veorq_s8(veorq_s8(v178, *(int8x16_t *)&v150[v176]), _Q7);
            v176 += 16;
          }
          while ( v176 != 96 );
          v149 = veorq_s8(v167, v156);
          v180 = &a1[v64];
          v181 = v304;
          *((_OWORD *)v180 + 2) = v303;
          *((_OWORD *)v180 + 3) = v181;
          v182 = v306;
          *((_OWORD *)v180 + 4) = v305;
          *((_OWORD *)v180 + 5) = v182;
          v183 = v302;
          *(int8x16_t *)v180 = __dst;
          *((int8x16_t *)v180 + 1) = v183;
          v147 = v148 + 96;
          v64 += 96;
          v150 += 96;
        }
        while ( v148 + 96 <= a4 );
        v299 = v149;
      }
      else
      {
        v148 = v64;
      }
      v184 = v148 + 64;
      if ( v148 + 64 <= a4 )
      {
        v186 = v299;
        do
        {
          v187 = 0;
          v185 = v184;
          do
          {
            v188 = vrev64q_s8((int8x16_t)v63);
            v300[v187] = vextq_s8(v188, v188, 8u);
            v63 = vaddq_s64(v63, (int64x2_t)xmmword_100560E60);
            ++v187;
          }
          while ( v187 != 4 );
          v189 = (uint64x2_t)a9[18];
          v190 = vrev64q_s8(*(int8x16_t *)((char *)a3 + v148));
          v191 = (uint64x2_t)veorq_s8(v186, vextq_s8(v190, v190, 8u));
          v192 = (int8x16_t)vmull_high_p64(v191, v189);
          v193 = (int8x16_t)vmull_p64(v191.u64[0], v189.u64[0]);
          v194 = veorq_s8(
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v191.i64[0], 0), v189),
                   (int8x16_t)vmull_high_p64(v191, (uint64x2_t)vdupq_lane_s64(v189.i64[0], 0)));
          v195 = a3 + 1;
          for ( jj = 17; jj != 14; --jj )
          {
            v197 = (uint64x2_t)a9[jj];
            v198 = vrev64q_s8(*(int8x16_t *)((char *)v195 + v148));
            v199 = (uint64x2_t)vextq_s8(v198, v198, 8u);
            v192 = veorq_s8(v192, (int8x16_t)vmull_high_p64(v199, v197));
            v193 = veorq_s8(v193, (int8x16_t)vmull_p64(v199.u64[0], v197.u64[0]));
            v194 = veorq_s8(
                     veorq_s8(v194, (int8x16_t)vmull_high_p64(v199, (uint64x2_t)vdupq_lane_s64(v197.i64[0], 0))),
                     (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v199.i64[0], 0), v197));
            ++v195;
          }
          v200 = 0;
          v201 = veorq_s8(v193, vextq_s8((int8x16_t)0LL, v194, 8u));
          v202 = veorq_s8(vextq_s8(v201, v201, 8u), (int8x16_t)vmull_p64(v201.u64[0], 0xC200000000000000LL));
          v203 = veorq_s8(
                   veorq_s8(vextq_s8(v202, v202, 8u), vextq_s8(v194, (int8x16_t)0LL, 8u)),
                   (int8x16_t)vmull_p64(v202.u64[0], 0xC200000000000000LL));
          do
          {
            _Q6 = v300[v200];
            __asm
            {
              AESE            V5.16B, V6.16B
              AESMC           V5.16B, V5.16B
            }
            for ( kk = 1; kk != 13; ++kk )
            {
              _Q6 = a9[kk];
              __asm
              {
                AESE            V5.16B, V6.16B
                AESMC           V5.16B, V5.16B
              }
            }
            _Q6 = a9[13];
            __asm { AESE            V5.16B, V6.16B }
            *(int8x16_t *)&a1[16 * v200 + v148] = veorq_s8(
                                                    veorq_s8(a9[14], *(int8x16_t *)((char *)&a3[v200] + v148)),
                                                    _Q5);
            ++v200;
          }
          while ( v200 != 4 );
          v186 = veorq_s8(v203, v192);
          v184 += 64;
          v148 += 64;
        }
        while ( v185 + 64 <= a4 );
        v299 = v186;
      }
      else
      {
        v185 = v148;
      }
      v213 = v185 + 32;
      if ( v185 + 32 <= a4 )
      {
        v214 = v299;
        do
        {
          v215 = 0;
          v216 = v185;
          v185 = v213;
          do
          {
            v217 = vrev64q_s8((int8x16_t)v63);
            v300[v215] = vextq_s8(v217, v217, 8u);
            v63 = vaddq_s64(v63, (int64x2_t)xmmword_100560E60);
            ++v215;
          }
          while ( v215 != 2 );
          v218 = 0;
          v219 = &a3->i8[v216];
          v220 = vrev64q_s8(*(int8x16_t *)((char *)a3 + v216));
          v221 = (uint64x2_t)veorq_s8(v214, vextq_s8(v220, v220, 8u));
          v223 = (uint64x2_t)a9[15];
          v222 = (uint64x2_t)a9[16];
          v224 = (int8x16_t)vmull_high_p64(v221, v222);
          v225 = (int8x16_t)vmull_p64(v221.u64[0], v222.u64[0]);
          v226 = vrev64q_s8(*(int8x16_t *)((char *)a3 + v216 + 16));
          v227 = (uint64x2_t)vextq_s8(v226, v226, 8u);
          v228 = veorq_s8(
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v221.i64[0], 0), v222),
                   veorq_s8(
                     veorq_s8(
                       (int8x16_t)vmull_high_p64(v221, (uint64x2_t)vdupq_lane_s64(v222.i64[0], 0)),
                       (int8x16_t)vmull_high_p64(v227, (uint64x2_t)vdupq_lane_s64(v223.i64[0], 0))),
                     (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v227.i64[0], 0), v223)));
          v229 = vextq_s8(v228, (int8x16_t)0LL, 8u);
          v230 = veorq_s8(
                   veorq_s8((int8x16_t)vmull_p64(v227.u64[0], v223.u64[0]), v225),
                   vextq_s8((int8x16_t)0LL, v228, 8u));
          v231 = veorq_s8(vextq_s8(v230, v230, 8u), (int8x16_t)vmull_p64(v230.u64[0], 0xC200000000000000LL));
          v232 = veorq_s8(
                   veorq_s8(veorq_s8((int8x16_t)vmull_high_p64(v227, v223), v224), v229),
                   (int8x16_t)vmull_p64(v231.u64[0], 0xC200000000000000LL));
          v233 = &a1[v216];
          v234 = 1;
          do
          {
            v235 = v234;
            _Q6 = v300[v218];
            __asm
            {
              AESE            V5.16B, V6.16B
              AESMC           V5.16B, V5.16B
            }
            for ( mm = 1; mm != 13; ++mm )
            {
              _Q6 = a9[mm];
              __asm
              {
                AESE            V5.16B, V6.16B
                AESMC           V5.16B, V5.16B
              }
            }
            v234 = 0;
            _Q6 = a9[13];
            __asm { AESE            V5.16B, V6.16B }
            *(int8x16_t *)&v233[v218 * 16] = veorq_s8(veorq_s8(a9[14], *(int8x16_t *)&v219[v218 * 16]), _Q5);
            v218 = 1;
          }
          while ( (v235 & 1) != 0 );
          v214 = veorq_s8(vextq_s8(v231, v231, 8u), v232);
          v213 = v185 + 32;
        }
        while ( v185 + 32 <= a4 );
        v299 = v214;
      }
      v245 = v185 + 16;
      if ( v185 + 16 >= a4 )
      {
        v247 = v185;
      }
      else
      {
        v246 = v299;
        do
        {
          v247 = v245;
          v248 = (uint64x2_t)a9[15];
          v249 = *(int8x16_t *)((char *)a3 + v185);
          v250 = vrev64q_s8(v249);
          v251 = (uint64x2_t)veorq_s8(v246, vextq_s8(v250, v250, 8u));
          v252 = veorq_s8(
                   (int8x16_t)vmull_high_p64((uint64x2_t)vdupq_lane_s64(v251.i64[0], 0), v248),
                   (int8x16_t)vmull_high_p64(v251, (uint64x2_t)vdupq_lane_s64(v248.i64[0], 0)));
          v253 = vextq_s8(v252, (int8x16_t)0LL, 8u);
          v254 = veorq_s8(vextq_s8((int8x16_t)0LL, v252, 8u), (int8x16_t)vmull_p64(v251.u64[0], v248.u64[0]));
          v255 = veorq_s8(vextq_s8(v254, v254, 8u), (int8x16_t)vmull_p64(v254.u64[0], 0xC200000000000000LL));
          v256 = veorq_s8(
                   veorq_s8(v253, (int8x16_t)vmull_high_p64(v251, v248)),
                   (int8x16_t)vmull_p64(v255.u64[0], 0xC200000000000000LL));
          v257 = vrev64q_s8((int8x16_t)v63);
          _Q7 = vextq_s8(v257, v257, 8u);
          __asm
          {
            AESE            V5.16B, V7.16B
            AESMC           V5.16B, V5.16B
          }
          for ( nn = 1; nn != 13; ++nn )
          {
            _Q7 = a9[nn];
            __asm
            {
              AESE            V5.16B, V7.16B
              AESMC           V5.16B, V5.16B
            }
          }
          v246 = veorq_s8(vextq_s8(v255, v255, 8u), v256);
          _Q6 = a9[13];
          __asm { AESE            V5.16B, V6.16B }
          *(int8x16_t *)&a1[v185] = veorq_s8(veorq_s8(a9[14], v249), _Q5);
          v63 = vaddq_s64(v63, (int64x2_t)xmmword_100560E60);
          v245 += 16;
          v185 = v247;
        }
        while ( v247 + 16 < a4 );
        v299 = v246;
      }
      v267.i64[0] = a4;
      v267.i64[1] = a7;
      v268 = (int8x16_t)vshlq_n_s64(v267, 3u);
      _Q2 = *a9;
      __asm
      {
        AESE            V21.16B, V2.16B
        AESMC           V21.16B, V21.16B
      }
      for ( i1 = 1; i1 != 13; ++i1 )
      {
        _Q1 = a9[i1];
        __asm
        {
          AESE            V21.16B, V1.16B
          AESMC           V21.16B, V21.16B
        }
      }
      v276 = vrev64q_s8(v268);
      v277 = vextq_s8(v276, v276, 8u);
      _Q1 = a9[13];
      __asm { AESE            V21.16B, V1.16B }
      v296 = (__int128)a9[14];
      v297 = _Q21;
      v280 = a4 - v247;
      if ( a4 == v247 )
      {
        __dst = v277;
        sub_100409520(a9, &v299, &__dst, 16);
      }
      else
      {
        v292 = v277;
        v293 = _Q1;
        v294 = _Q2;
        v295 = v63;
        memcpy(&__dst, &a3->i8[v247], a4 - v247);
        if ( v280 <= 0xF )
          bzero(&__dst.i8[v280], v247 - a4 + 16);
        v302 = v292;
        sub_100409520(a9, &v299, &__dst, 32);
        _Q1 = v294;
        __asm
        {
          AESE            V0.16B, V1.16B
          AESMC           V0.16B, V0.16B
        }
        for ( i2 = 1; i2 != 13; ++i2 )
        {
          _Q1 = a9[i2];
          __asm
          {
            AESE            V0.16B, V1.16B
            AESMC           V0.16B, V0.16B
          }
        }
        _Q2 = v293;
        __asm { AESE            V0.16B, V2.16B }
        __dst = veorq_s8(veorq_s8(__dst, (int8x16_t)v296), _Q0);
        memcpy(&a1[v247], &__dst, a4 - v247);
      }
      v290 = vrev64q_s8(v299);
      v298 = veorq_s8(veorq_s8((int8x16_t)v296, v297), vextq_s8(v290, v290, 8u));
      if ( (unsigned int)crypto_verify_16(a5, (__int64)&v298) )
      {
        sodium_memzero(&v298, 0x10u);
        memset(a1, 208, a4);
        return 0xFFFFFFFFLL;
      }
      else
      {
        return 0;
      }
    }
  }
  else if ( a4 <= 0xFFFFFFFFFFFFFF3FLL
         && a7 <= 0xFFFFFFFFFFFFFF3FLL
         && (a7 + 15) >> 4 <= a7
         && a4 <= 0xFFFFFFFD0LL
         && (a4 + 15) >> 4 <= a4 )
  {
    v65.i32[3] = 0;
    __dst = 0u;
    v65.i64[0] = *(_QWORD *)a8;
    v65.i32[2] = *(_DWORD *)(a8 + 8);
    v297 = v65;
    sub_100409520(a9, &__dst, a6, a7 & 0xFFFFFFFFFFFFFFF0LL);
    if ( (a7 & 0xF) != 0 )
    {
      v300[0] = 0u;
      __memcpy_chk(v300, a6 + a7 - (a7 & 0xF), a7 & 0xF, 16);
      sub_100409520(a9, &__dst, v300, 16);
    }
    sub_100409520(a9, &__dst, a3, a4 & 0xFFFFFFFF0LL);
    if ( (a4 & 0xF) != 0 )
    {
      v300[0] = 0u;
      __memcpy_chk(v300, &a3->i8[a4 - (a4 & 0xF)], a4 & 0xF, 16);
      sub_100409520(a9, &__dst, v300, 16);
    }
    v66.i64[0] = a4;
    v66.i64[1] = a7;
    v67 = (int8x16_t)vshlq_n_s64(v66, 3u);
    _Q2 = v297;
    _Q2.i32[3] = 0x1000000;
    __asm
    {
      AESE            V3.16B, V2.16B
      AESMC           V3.16B, V3.16B
    }
    for ( i3 = 1; i3 != 13; ++i3 )
    {
      _Q1 = a9[i3];
      __asm
      {
        AESE            V3.16B, V1.16B
        AESMC           V3.16B, V3.16B
      }
    }
    v79 = vrev64q_s8(v67);
    _Q1 = a9[13];
    v81 = a9[14];
    __asm { AESE            V3.16B, V1.16B }
    v296 = (__int128)_Q3;
    v297 = v81;
    v299 = vextq_s8(v79, v79, 8u);
    sub_100409520(a9, &__dst, &v299, 16);
    v83 = vrev64q_s8(__dst);
    v300[0] = veorq_s8(veorq_s8(v297, vextq_s8(v83, v83, 8u)), (int8x16_t)v296);
    v59 = crypto_verify_16(a5, (__int64)v300);
    sodium_memzero(v300, 0x10u);
  }
  return v59;
}
