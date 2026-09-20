// _lwip_cpu_in_cksum_mbuf @ 0x10043d0b0
__int64 __fastcall lwip_cpu_in_cksum_mbuf(
        __int64 **a1,
        __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        __n128 a5,
        __n128 a6,
        __n128 a7,
        uint64x2_t a8,
        __n128 a9,
        __n128 a10,
        __n128 a11,
        __n128 a12)
{
  __int64 v12; // x5
  __int64 v13; // x6
  __int64 v14; // x6
  uint32x4_t *v15; // x8
  unsigned __int64 v17; // x7
  int v18; // t1
  __int64 v19; // x4
  int v20; // t1
  __int32 v21; // t1
  bool v22; // cc
  uint64x2_t v23; // q0
  uint64x2_t v24; // q1
  uint64x2_t v25; // q2
  uint32x4_t v26; // q4
  uint32x4_t v27; // q5
  uint32x4_t v28; // q6
  uint32x4_t v29; // q7
  uint32x4_t *v30; // x8
  int64x2_t v31; // q0
  int64x2_t v32; // q2
  uint32x4_t *v33; // x8
  __int64 v34; // x9
  __int64 v35; // x10
  __int64 v36; // x11
  __int64 v37; // x12
  bool v38; // cf
  unsigned __int64 v39; // x7
  unsigned __int64 v40; // x7
  _BOOL8 v41; // off
  unsigned __int64 v42; // x7
  _BOOL8 v43; // off
  __int64 v44; // x9
  __int64 v45; // x10
  __int64 v46; // t1
  unsigned __int32 v47; // t1
  unsigned int v48; // t1
  unsigned int v49; // w0
  __n128 v50; // [xsp+0h] [xbp-80h]
  __n128 v51; // [xsp+10h] [xbp-70h]
  __n128 v52; // [xsp+20h] [xbp-60h]
  uint64x2_t v53; // [xsp+30h] [xbp-50h]
  __n128 v54; // [xsp+40h] [xbp-40h]
  __n128 v55; // [xsp+50h] [xbp-30h]
  __n128 v56; // [xsp+60h] [xbp-20h]
  __n128 v57; // [xsp+70h] [xbp-10h]

  v12 = 0;
  a4 = (unsigned int)a4;
  while ( a1 )
  {
    v13 = *((unsigned int *)a1 + 6);
    if ( v13 > a3 )
    {
      v14 = v13 - a3;
      v15 = (uint32x4_t *)((char *)a1[2] + a3);
      while ( 2 )
      {
        if ( !v14 )
          goto LABEL_41;
        if ( v14 > a2 )
          v14 = a2;
        a2 -= v14;
        v17 = 0;
        if ( ((unsigned __int8)v15 & 1) != 0 )
        {
          v18 = v15->u8[0];
          v15 = (uint32x4_t *)((char *)v15 + 1);
          v12 ^= 1uLL;
          --v14;
          v17 = (unsigned int)(v18 << 8);
        }
        v19 = v12;
        if ( ((unsigned __int8)v15 & 2) != 0 )
        {
          if ( v14 >= 2 )
          {
            v20 = v15->u16[0];
            v15 = (uint32x4_t *)((char *)v15 + 2);
            v14 -= 2;
            v17 = (unsigned int)(v17 + v20);
            break;
          }
LABEL_36:
          if ( (v14 & 1) != 0 )
          {
            v17 += __CFADD__(v17, v15->u8[0]) + (unsigned __int64)v15->u8[0];
            v12 ^= 1uLL;
          }
          if ( v19 )
            v17 = __ROR8__(v17, 56);
          a4 = (unsigned int)(a4 + HIDWORD(v17) + v17) + ((a4 + HIDWORD(v17) + (unsigned int)v17) >> 32);
LABEL_41:
          a1 = (__int64 **)*a1;
          if ( a2 <= 0 )
          {
            v49 = (unsigned __int16)(HIWORD(a4) + WORD2(a4) + WORD1(a4) + a4)
                + ((HIWORD(a4) + WORD2(a4) + WORD1(a4) + (unsigned int)(unsigned __int16)a4) >> 16);
            return (unsigned __int16)(v49 + HIWORD(v49));
          }
          if ( !a1 )
            return -1;
          v14 = *((unsigned int *)a1 + 6);
          v15 = (uint32x4_t *)a1[2];
          continue;
        }
        break;
      }
      if ( ((unsigned __int8)v15 & 4) != 0 )
      {
        if ( v14 >= 4 )
        {
          v21 = v15->i32[0];
          v15 = (uint32x4_t *)((char *)v15 + 4);
          v14 -= 4;
          v17 = __CFADD__((_DWORD)v17, v21) + (unsigned __int64)(unsigned int)(v17 + v21);
          goto LABEL_21;
        }
      }
      else
      {
LABEL_21:
        v22 = v14 < 64;
        v14 -= 64;
        if ( !v22 )
        {
          v50 = a5;
          v51 = a6;
          v52 = a7;
          v53 = a8;
          v54 = a9;
          v55 = a10;
          v56 = a11;
          v57 = a12;
          a8.i32[0] = v17;
          v23 = 0;
          v24 = 0;
          v25 = 0;
          v26 = *v15;
          v27 = v15[1];
          v28 = v15[2];
          v29 = v15[3];
          v15 += 4;
          v22 = v14 < 64;
          for ( v14 -= 64; !v22; v15 = v30 + 1 )
          {
            v22 = v14 < 64;
            v14 -= 64;
            v23 = vpadalq_u32(v23, v26);
            v26 = *v15;
            v30 = v15 + 1;
            v24 = vpadalq_u32(v24, v27);
            v27 = *v30++;
            v25 = vpadalq_u32(v25, v28);
            v28 = *v30++;
            a8 = vpadalq_u32(a8, v29);
            v29 = *v30;
          }
          v31 = vaddq_s64((int64x2_t)vpadalq_u32(v23, v26), (int64x2_t)vpadalq_u32(v24, v27));
          v32 = vaddq_s64((int64x2_t)vpadalq_u32(v25, v28), (int64x2_t)vpadalq_u32(a8, v29));
          v31.i64[0] = vaddvq_s64(v31);
          v32.i64[0] = vaddvq_s64(v32);
          v17 = vaddq_s64(v31, v32).u64[0];
          a5 = v50;
          a6 = v51;
          a7 = v52;
          a8 = v53;
          a9 = v54;
          a10 = v55;
          a11 = v56;
          a12 = v57;
        }
        if ( (v14 & 0x20) != 0 )
        {
          v34 = v15->i64[0];
          v35 = v15->i64[1];
          v33 = v15 + 1;
          v36 = v33->i64[0];
          v37 = v33->i64[1];
          v15 = v33 + 1;
          v38 = __CFADD__(v17, v34);
          v39 = v17 + v34;
          v41 = v38;
          v38 = __CFADD__(v38, v39);
          v40 = v41 + v39;
          v38 |= __CFADD__(v35, v40);
          v40 += v35;
          v43 = v38;
          v38 = __CFADD__(v38, v40);
          v42 = v43 + v40;
          v17 = (__CFADD__(v38 | (unsigned __int8)__CFADD__(v36, v42), v36 + v42)
               | (unsigned __int8)__CFADD__(v37, (v38 | (unsigned __int8)__CFADD__(v36, v42)) + v36 + v42))
              + v37
              + (v38 | (unsigned __int8)__CFADD__(v36, v42))
              + v36
              + v42;
        }
        if ( (v14 & 0x10) != 0 )
        {
          v44 = v15->i64[0];
          v45 = v15->i64[1];
          ++v15;
          v17 += (__CFADD__(__CFADD__(v17, v44), v17 + v44)
                | (unsigned __int8)__CFADD__(v45, __CFADD__(v17, v44) + v17 + v44))
               + v45
               + __CFADD__(v17, v44)
               + v44;
        }
        if ( (v14 & 8) != 0 )
        {
          v46 = v15->i64[0];
          v15 = (uint32x4_t *)((char *)v15 + 8);
          v17 += __CFADD__(v17, v46) + v46;
        }
        if ( (v14 & 4) != 0 )
        {
          v47 = v15->i32[0];
          v15 = (uint32x4_t *)((char *)v15 + 4);
          v17 += __CFADD__(v17, v47) + (unsigned __int64)v47;
        }
      }
      if ( (v14 & 2) != 0 )
      {
        v48 = v15->u16[0];
        v15 = (uint32x4_t *)((char *)v15 + 2);
        v17 += __CFADD__(v17, v48) + (unsigned __int64)v48;
      }
      goto LABEL_36;
    }
    a3 -= v13;
    if ( !a2 )
      return (unsigned int)a4;
    a1 = (__int64 **)*a1;
  }
  return -1;
}
