// _ge25519_sub @ 0x100414b38
int64x2_t __fastcall ge25519_sub(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x8
  int64x2_t v7; // q1
  __int64 v8; // x20
  __int64 v9; // x8
  int64x2_t v10; // q2
  int64x2_t v11; // q1
  int64x2_t result; // q0
  __int64 v13; // x8
  int64x2_t v14; // [xsp+0h] [xbp-70h]
  int64x2_t v15; // [xsp+10h] [xbp-60h]
  int64x2_t v16[2]; // [xsp+20h] [xbp-50h] BYREF
  __int64 v17; // [xsp+40h] [xbp-30h]

  v6 = *(_QWORD *)(a2 + 32) + *(_QWORD *)(a2 + 72);
  v7 = vaddq_s64(*(int64x2_t *)(a2 + 16), *(int64x2_t *)(a2 + 56));
  *(int64x2_t *)a1 = vaddq_s64(*(int64x2_t *)a2, *(int64x2_t *)(a2 + 40));
  *(int64x2_t *)(a1 + 16) = v7;
  *(_QWORD *)(a1 + 32) = v6;
  sub_1004141B4(a1 + 40, a2 + 40, a2);
  sub_100413E38(a1 + 80, a1, a3 + 40);
  sub_100413E38(a1 + 40, a1 + 40, a3);
  sub_100413E38(a1 + 120, a3 + 120, a2 + 120);
  sub_100413E38(a1, a2 + 80, a3 + 80);
  v8 = *(_QWORD *)(a1 + 32);
  v17 = 2 * v8;
  v14 = vaddq_s64(*(int64x2_t *)(a1 + 16), *(int64x2_t *)(a1 + 16));
  v15 = vaddq_s64(*(int64x2_t *)a1, *(int64x2_t *)a1);
  v16[0] = v15;
  v16[1] = v14;
  sub_1004141B4(a1, a1 + 80, a1 + 40);
  v9 = *(_QWORD *)(a1 + 72) + *(_QWORD *)(a1 + 112);
  v10 = *(int64x2_t *)(a1 + 96);
  *(int64x2_t *)(a1 + 40) = vaddq_s64(*(int64x2_t *)(a1 + 40), *(int64x2_t *)(a1 + 80));
  *(int64x2_t *)(a1 + 56) = vaddq_s64(*(int64x2_t *)(a1 + 56), v10);
  *(_QWORD *)(a1 + 72) = v9;
  sub_1004141B4(a1 + 80, v16, a1 + 120);
  v11 = vaddq_s64(*(int64x2_t *)(a1 + 136), v14);
  result = vaddq_s64(*(int64x2_t *)(a1 + 120), v15);
  v13 = *(_QWORD *)(a1 + 152) + 2 * v8;
  *(int64x2_t *)(a1 + 120) = result;
  *(int64x2_t *)(a1 + 136) = v11;
  *(_QWORD *)(a1 + 152) = v13;
  return result;
}
