// _sodium_base642bin @ 0x10041275c
__int64 __fastcall sodium_base642bin(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        char *a5,
        unsigned __int64 *a6,
        _QWORD *a7,
        unsigned int a8)
{
  char v8; // w24
  _QWORD *v9; // x26
  unsigned __int64 *v10; // x25
  unsigned __int64 v14; // x20
  unsigned __int64 v15; // x21
  int8x8_t v16; // d8
  unsigned __int64 v17; // x28
  unsigned int v18; // w1
  int32x2_t v19; // d0
  int32x2_t v20; // d0
  unsigned __int32 v21; // w8
  int v22; // w8
  char v23; // w8
  unsigned int v24; // w9
  unsigned __int64 v25; // x27
  __int64 result; // x0
  unsigned __int64 v27; // x24
  unsigned __int64 v28; // x20
  int v29; // w1
  int v30; // w23
  unsigned __int64 v33; // [xsp+10h] [xbp-B0h]
  unsigned int v36; // [xsp+2Ch] [xbp-94h]

  if ( (a8 & 0xFFFFFFF9) != 1 )
    sodium_misuse(a1, a2, a3);
  v8 = a8;
  v9 = a7;
  v10 = a6;
  if ( a4 )
  {
    v14 = 0;
    v36 = 0;
    v33 = 0;
    v15 = 0;
    v16 = vbsl_s8(
            (int8x8_t)vcltz_s32(vshl_n_s32(vdup_n_s32(a8 < 4), 0x1Fu)),
            (int8x8_t)0x3FD400003FD0LL,
            (int8x8_t)0x3FD200003FA0LL);
    while ( 2 )
    {
      v17 = v15;
      while ( 1 )
      {
        v18 = *(char *)(a3 + v17);
        v19 = vdup_n_s32(v18);
        v20 = (int32x2_t)vorr_s8(
                           vbic_s8(
                             (int8x8_t)0x3E0000003FLL,
                             (int8x8_t)vshr_n_u32(
                                         (uint32x2_t)vadd_s32(
                                                       (int32x2_t)veor_s8(v16, (int8x8_t)v19),
                                                       (int32x2_t)0x100000001LL),
                                         8u)),
                           vand_s8(
                             vbic_s8(
                               vbic_s8(
                                 (int8x8_t)vadd_s32(v19, (int32x2_t)0x4000000B9LL),
                                 (int8x8_t)vshr_n_u32((uint32x2_t)vadd_s32(v19, (int32x2_t)0xFFD00000FF9FLL), 8u)),
                               (int8x8_t)vshr_n_u32((uint32x2_t)vsub_s32((int32x2_t)0x390000007ALL, v19), 8u)),
                             (int8x8_t)0xFF000000FFLL));
        v21 = vorr_s8((int8x8_t)v20, (int8x8_t)vdup_lane_s32(v20, 1)).u32[0]
            | (unsigned __int8)(~((unsigned __int16)(90 - *(char *)(a3 + v17)) >> 8)
                              & ~((unsigned __int16)(*(char *)(a3 + v17) - 65) >> 8)
                              & (*(_BYTE *)(a3 + v17) - 65));
        v22 = (unsigned __int8)(((unsigned __int16)((*(char *)(a3 + v17) ^ 0xFFBE) + 1) >> 8)
                              & ~((unsigned __int16)-(__int16)v21 >> 8))
            | v21;
        if ( v22 != 255 )
          break;
        if ( !a5 )
          goto LABEL_15;
        if ( !strchr(a5, v18) )
        {
          v23 = 0;
          goto LABEL_18;
        }
        if ( ++v17 >= a4 )
        {
          v23 = 0;
          if ( a4 <= v15 + 1 )
            ++v15;
          else
            v15 = a4;
          goto LABEL_22;
        }
      }
      v36 = v22 + (v36 << 6);
      if ( v14 < 2 )
      {
        v14 += 6LL;
LABEL_14:
        v15 = v17 + 1;
        if ( v17 + 1 < a4 )
          continue;
LABEL_15:
        v23 = 0;
        goto LABEL_22;
      }
      break;
    }
    if ( v33 < a2 )
    {
      *(_BYTE *)(a1 + v33++) = v36 >> (v14 - 2);
      v14 -= 2LL;
      goto LABEL_14;
    }
    v14 -= 2LL;
    *__error() = 34;
    v23 = 1;
LABEL_18:
    v15 = v17;
LABEL_22:
    v9 = a7;
    if ( v14 > 4 )
    {
      v25 = 0;
      result = 0xFFFFFFFFLL;
      v10 = a6;
      if ( !a7 )
        goto LABEL_24;
      goto LABEL_48;
    }
    v10 = a6;
    v25 = v33;
    v24 = v36;
  }
  else
  {
    v14 = 0;
    v24 = 0;
    v23 = 0;
    v15 = 0;
    v25 = 0;
  }
  result = 0xFFFFFFFFLL;
  if ( (v23 & 1) != 0 || (v24 & ~(-1 << v14)) != 0 )
  {
    v25 = 0;
    goto LABEL_47;
  }
  if ( (v8 & 2) != 0 || v14 < 2 )
  {
LABEL_40:
    result = 0;
    if ( a5 && v15 < a4 )
    {
      while ( 1 )
      {
        result = (__int64)strchr(a5, *(char *)(a3 + v15));
        if ( !result )
          break;
        if ( a4 == ++v15 )
        {
          result = 0;
          v15 = a4;
          if ( v9 )
            goto LABEL_48;
          goto LABEL_24;
        }
      }
    }
LABEL_47:
    if ( !v9 )
      goto LABEL_24;
    goto LABEL_48;
  }
  v27 = v14 >> 1;
  if ( v15 <= a4 )
    v28 = a4;
  else
    v28 = v15;
  while ( 1 )
  {
    if ( v28 == v15 )
    {
      v30 = 34;
      goto LABEL_54;
    }
    __dmb(9u);
    v29 = *(char *)(a3 + v15);
    if ( v29 != 61 )
      break;
    --v27;
LABEL_39:
    ++v15;
    if ( !v27 )
      goto LABEL_40;
  }
  if ( a5 && strchr(a5, v29) )
    goto LABEL_39;
  v30 = 22;
  v28 = v15;
LABEL_54:
  v25 = 0;
  *__error() = v30;
  result = 0xFFFFFFFFLL;
  v15 = v28;
  if ( v9 )
  {
LABEL_48:
    *v9 = a3 + v15;
    goto LABEL_49;
  }
LABEL_24:
  if ( v15 != a4 )
  {
    *__error() = 22;
    result = 0xFFFFFFFFLL;
  }
LABEL_49:
  if ( v10 )
    *v10 = v25;
  return result;
}
