// _ngtcp2_pq_pop @ 0x1004914fc
__int64 __fastcall ngtcp2_pq_pop(__int64 a1, __int64 a2)
{
  __int64 v2; // x8

  v2 = *(_QWORD *)(a1 + 16);
  if ( !v2 )
    sub_10052B5C0(a1, a2);
  **(_QWORD **)a1 = *(_QWORD *)(*(_QWORD *)a1 + 8 * v2 - 8);
  ***(_QWORD ***)a1 = 0;
  *(_QWORD *)(a1 + 16) = v2 - 1;
  return sub_100458A9C(a1, 0);
}
