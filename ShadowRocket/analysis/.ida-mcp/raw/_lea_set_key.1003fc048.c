// _lea_set_key @ 0x1003fc048
__int64 __fastcall lea_set_key(char *a1, const void *a2, __int64 a3)
{
  __int64 result; // x0
  __int64 v6; // x8
  __int64 v7; // x9
  char v8; // w15
  int v9; // w16
  char v10; // w17
  __int64 v11; // x0
  unsigned __int64 v12; // t2
  __int64 v13; // x1
  __int64 v14; // x1
  __int64 v15; // x17
  __int64 v16; // x15
  __int64 v17; // x16
  unsigned __int64 v18; // x13
  unsigned int v19; // w8
  unsigned int v20; // w9
  _DWORD *v21; // x10
  int8x16_t v22; // q4
  int32x4_t v23; // q5
  unsigned int v24; // w14
  unsigned __int64 v25; // t2
  int32x4_t v26; // q6
  uint32x4_t v27; // q16
  uint32x4_t v28; // q5
  __int64 v29; // x15
  int v30; // w8
  int v31; // w13
  _DWORD *v32; // x9
  int v33; // w14
  int v34; // w16
  int v35; // w17
  unsigned __int64 v36; // t2
  _OWORD v37[2]; // [xsp+0h] [xbp-50h] BYREF

  memset(v37, 0, sizeof(v37));
  result = 0xFFFFFFFFLL;
  if ( a1 && a2 )
  {
    switch ( a3 )
    {
      case 16LL:
        bzero(a1, 0x304u);
        a1[768] = 24;
        memcpy(v37, a2, 0x10u);
        v29 = 0;
        v31 = v37[0];
        v30 = DWORD1(v37[0]);
        v32 = a1 + 12;
        v33 = DWORD2(v37[0]);
        v34 = HIDWORD(v37[0]);
        do
        {
          v35 = dword_100659C80[v29 & 3];
          HIDWORD(v36) = v31 + __ROR4__(v35, -(char)v29);
          LODWORD(v36) = HIDWORD(v36);
          v31 = v36 >> 31;
          HIDWORD(v36) = v30 + __ROR4__(v35, -(char)(v29 + 1));
          LODWORD(v36) = HIDWORD(v36);
          v30 = v36 >> 29;
          HIDWORD(v36) = v33 + __ROR4__(v35, -2 - v29);
          LODWORD(v36) = HIDWORD(v36);
          v33 = v36 >> 26;
          *(v32 - 3) = v31;
          *(v32 - 2) = v30;
          HIDWORD(v36) = v34 + __ROR4__(v35, -3 - v29);
          LODWORD(v36) = HIDWORD(v36);
          v34 = v36 >> 21;
          *(v32 - 1) = v33;
          *v32 = v30;
          v32[1] = v34;
          v32[2] = v30;
          v32 += 6;
          ++v29;
        }
        while ( v29 != 24 );
        break;
      case 24LL:
        bzero(a1, 0x304u);
        a1[768] = 28;
        memcpy(v37, a2, 0x18u);
        v18 = 0;
        v19 = v37[0];
        v20 = DWORD1(v37[0]);
        v21 = dword_100659C80;
        v22.i64[0] = 0x1F0000001FLL;
        v22.i64[1] = 0x1F0000001FLL;
        v23 = *(int32x4_t *)((char *)v37 + 8);
        do
        {
          v24 = v21[-6 * (v18 / 6)];
          HIDWORD(v25) = v19 + __ROR4__(v24, -(char)v18);
          LODWORD(v25) = HIDWORD(v25);
          v19 = v25 >> 31;
          v26 = vdupq_n_s32(v18);
          HIDWORD(v25) = v20 + __ROR4__(v24, -(char)(v18 + 1));
          LODWORD(v25) = HIDWORD(v25);
          v20 = v25 >> 29;
          *(_QWORD *)&v37[0] = __PAIR64__(v20, v19);
          v27 = (uint32x4_t)vdupq_n_s32(v24);
          v28 = (uint32x4_t)vaddq_s32(
                              v23,
                              (int32x4_t)vorrq_s8(
                                           (int8x16_t)vshlq_u32(
                                                        v27,
                                                        (uint32x4_t)vandq_s8(
                                                                      (int8x16_t)vaddq_s32(
                                                                                   v26,
                                                                                   (int32x4_t)xmmword_100659C40),
                                                                      v22)),
                                           (int8x16_t)vshlq_u32(
                                                        v27,
                                                        (uint32x4_t)vnegq_s32((int32x4_t)vandq_s8(
                                                                                           (int8x16_t)vsubq_s32((int32x4_t)xmmword_100659C50, v26),
                                                                                           v22)))));
          v23 = (int32x4_t)vorrq_s8(
                             (int8x16_t)vshlq_u32(v28, (uint32x4_t)xmmword_100659C70),
                             (int8x16_t)vshlq_u32(v28, (uint32x4_t)xmmword_100659C60));
          *(int32x4_t *)((char *)v37 + 8) = v23;
          *(_OWORD *)a1 = v37[0];
          *((_QWORD *)a1 + 2) = *(_QWORD *)&v37[1];
          a1 += 24;
          ++v21;
          ++v18;
        }
        while ( v18 != 28 );
        break;
      case 32LL:
        bzero(a1, 0x304u);
        a1[768] = 32;
        memcpy(v37, a2, sizeof(v37));
        v6 = 0;
        v7 = 0;
        do
        {
          v8 = v7;
          v9 = dword_100659C80[v7 & 7];
          v10 = 6 * v7;
          v11 = (6 * v7) & 6;
          HIDWORD(v12) = *((_DWORD *)v37 + v11) + __ROR4__(v9, -(char)v7);
          LODWORD(v12) = HIDWORD(v12);
          *((_DWORD *)v37 + v11) = v12 >> 31;
          LODWORD(v11) = (6 * v7++) & 6;
          HIDWORD(v12) = *((_DWORD *)v37 + ((unsigned int)v11 | 1)) + __ROR4__(v9, -(char)v7);
          LODWORD(v12) = HIDWORD(v12);
          *((_DWORD *)v37 + ((unsigned int)v11 | 1)) = v12 >> 29;
          v13 = (v10 + 2) & 6;
          HIDWORD(v12) = *((_DWORD *)v37 + v13) + __ROR4__(v9, -2 - v8);
          LODWORD(v12) = HIDWORD(v12);
          *((_DWORD *)v37 + v13) = v12 >> 26;
          v14 = (v10 + 3) & 7;
          HIDWORD(v12) = *((_DWORD *)v37 + v14) + __ROR4__(v9, -3 - v8);
          LODWORD(v12) = HIDWORD(v12);
          *((_DWORD *)v37 + v14) = v12 >> 21;
          LODWORD(v11) = v11 ^ 4;
          HIDWORD(v12) = *((_DWORD *)v37 + (unsigned int)v11) + __ROR4__(v9, -4 - v8);
          LODWORD(v12) = HIDWORD(v12);
          *((_DWORD *)v37 + (unsigned int)v11) = v12 >> 19;
          v15 = (v10 + 5) & 7;
          HIDWORD(v12) = *((_DWORD *)v37 + v15) + __ROR4__(v9, -5 - v8);
          LODWORD(v12) = HIDWORD(v12);
          *((_DWORD *)v37 + v15) = v12 >> 15;
          v16 = 6;
          v17 = v6;
          do
          {
            *(_DWORD *)&a1[4 * v17] = *((_DWORD *)v37 + (v17 & 7));
            ++v17;
            --v16;
          }
          while ( v16 );
          v6 += 6;
        }
        while ( v7 != 32 );
        break;
      default:
        return result;
    }
    return 0;
  }
  return result;
}
