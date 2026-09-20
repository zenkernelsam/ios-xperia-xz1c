// _ge25519_p3_to_cached @ 0x100414a1c
__int64 __fastcall ge25519_p3_to_cached(__int64 a1, __int64 a2)
{
  __int64 v4; // x8
  int64x2_t v5; // q1
  __int128 v6; // q0
  __int128 v7; // q1

  v4 = *(_QWORD *)(a2 + 32) + *(_QWORD *)(a2 + 72);
  v5 = vaddq_s64(*(int64x2_t *)(a2 + 16), *(int64x2_t *)(a2 + 56));
  *(int64x2_t *)a1 = vaddq_s64(*(int64x2_t *)a2, *(int64x2_t *)(a2 + 40));
  *(int64x2_t *)(a1 + 16) = v5;
  *(_QWORD *)(a1 + 32) = v4;
  sub_1004141B4(a1 + 40, a2 + 40, a2);
  v6 = *(_OWORD *)(a2 + 80);
  v7 = *(_OWORD *)(a2 + 96);
  *(_QWORD *)(a1 + 112) = *(_QWORD *)(a2 + 112);
  *(_OWORD *)(a1 + 80) = v6;
  *(_OWORD *)(a1 + 96) = v7;
  return sub_100413E38(a1 + 120, a2 + 120, &unk_10065B410);
}
