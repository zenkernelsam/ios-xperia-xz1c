// _ngtcp2_cc_brutal_init @ 0x1004712fc
__int64 __fastcall ngtcp2_cc_brutal_init(__int64 a1, __int64 a2, __int64 a3, __int64 a4, int a5)
{
  __int64 v5; // x8
  int v6; // w9

  *(_QWORD *)(a1 + 16) = sub_1004713FC;
  *(_QWORD *)(a1 + 24) = 0;
  *(_QWORD *)a1 = a2;
  *(_QWORD *)(a1 + 8) = sub_100471394;
  v5 = 125000;
  *(_QWORD *)(a1 + 32) = 0;
  *(_QWORD *)(a1 + 40) = 0;
  *(_QWORD *)(a1 + 48) = sub_100471460;
  *(_QWORD *)(a1 + 56) = sub_100471468;
  if ( a4 )
    v5 = a4;
  if ( a5 )
    v6 = a5;
  else
    v6 = 20;
  *(_DWORD *)(a1 + 216) = v6;
  *(_QWORD *)(a1 + 64) = sub_100471470;
  *(_QWORD *)(a1 + 72) = v5;
  *(_QWORD *)(a1 + 80) = 0x3FF0000000000000LL;
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_OWORD *)(a1 + 120) = 0u;
  *(_OWORD *)(a1 + 136) = 0u;
  *(_OWORD *)(a1 + 152) = 0u;
  *(_OWORD *)(a1 + 168) = 0u;
  *(_OWORD *)(a1 + 184) = 0u;
  *(_QWORD *)(a1 + 200) = 0;
  *(_QWORD *)(a1 + 208) = v5;
  *(_QWORD *)(a3 + 120) = -1;
  *(_QWORD *)(a3 + 128) = -1;
  return sub_100471590();
}
