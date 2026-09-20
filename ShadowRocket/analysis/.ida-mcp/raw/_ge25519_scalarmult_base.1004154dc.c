// _ge25519_scalarmult_base @ 0x1004154dc
__int64 __fastcall ge25519_scalarmult_base(__int64 a1, int8x16_t *a2)
{
  __int64 v3; // x8
  int8x16_t v4; // q0
  int8x16_t v5; // t1
  char *v6; // x10
  __int64 v7; // x9
  int v8; // w8
  int v9; // w11
  __int64 v10; // x20
  unsigned __int64 v11; // x24
  __int128 *v12; // x22
  bool v13; // cf
  __int128 v14; // q1
  __int64 v15; // x8
  __int128 v16; // q1
  __int64 v17; // x9
  __int128 v18; // q1
  __int64 v19; // x20
  unsigned __int64 v20; // x21
  __int64 result; // x0
  _BYTE v22[120]; // [xsp+8h] [xbp-218h] BYREF
  _BYTE v23[160]; // [xsp+80h] [xbp-1A0h] BYREF
  _OWORD v24[2]; // [xsp+120h] [xbp-100h] BYREF
  __int64 v25; // [xsp+140h] [xbp-E0h]
  __int128 v26; // [xsp+148h] [xbp-D8h]
  __int128 v27; // [xsp+158h] [xbp-C8h]
  __int64 v28; // [xsp+168h] [xbp-B8h]
  __int128 v29; // [xsp+170h] [xbp-B0h]
  __int128 v30; // [xsp+180h] [xbp-A0h]
  __int64 v31; // [xsp+190h] [xbp-90h]
  _BYTE v32[63]; // [xsp+198h] [xbp-88h] BYREF
  char v33; // [xsp+1D7h] [xbp-49h]
  int8x16x2_t v34; // 0:q2.16,16:q3.16

  v3 = 0;
  v4.i64[0] = 0xF0F0F0F0F0F0F0FLL;
  v4.i64[1] = 0xF0F0F0F0F0F0F0FLL;
  do
  {
    v5 = *a2++;
    v34.val[0] = vandq_s8(v5, v4);
    v34.val[1] = (int8x16_t)vshrq_n_u8((uint8x16_t)v5, 4u);
    v6 = &v32[v3];
    vst2q_s8(v6, v34);
    v3 += 32;
  }
  while ( v3 != 64 );
  v7 = 0;
  v8 = 0;
  do
  {
    v9 = (unsigned __int8)v32[v7] + v8;
    v8 = (v9 + 8) << 24 >> 28;
    v32[v7++] = v9 - ((v9 + 8) & 0xF0);
  }
  while ( v7 != 63 );
  v10 = 0;
  v33 += v8;
  *(_OWORD *)a1 = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  v11 = 1;
  *(_QWORD *)(a1 + 40) = 1;
  *(_QWORD *)(a1 + 32) = 0;
  *(_OWORD *)(a1 + 48) = 0u;
  *(_OWORD *)(a1 + 64) = 0u;
  *(_QWORD *)(a1 + 80) = 1;
  v12 = (__int128 *)(a1 + 80);
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_OWORD *)(a1 + 120) = 0u;
  *(_OWORD *)(a1 + 136) = 0u;
  *(_QWORD *)(a1 + 152) = 0;
  do
  {
    sub_100415714(v22, v10, (unsigned int)(char)v32[v11]);
    sub_100415388(v23, a1, v22);
    ge25519_p1p1_to_p3(a1, (__int64)v23);
    v10 = (unsigned int)(v10 + 1);
    v13 = v11 >= 0x3E;
    v11 += 2LL;
  }
  while ( !v13 );
  v14 = *(_OWORD *)(a1 + 16);
  v24[0] = *(_OWORD *)a1;
  v24[1] = v14;
  v15 = *(_QWORD *)(a1 + 32);
  v16 = *(_OWORD *)(a1 + 56);
  v26 = *(_OWORD *)(a1 + 40);
  v27 = v16;
  v17 = *(_QWORD *)(a1 + 72);
  v25 = v15;
  v28 = v17;
  v18 = *(_OWORD *)(a1 + 96);
  v29 = *v12;
  v30 = v18;
  v31 = *(_QWORD *)(a1 + 112);
  sub_100415288(v23, v24);
  ge25519_p1p1_to_p2((__int64)v24, (__int64)v23);
  sub_100415288(v23, v24);
  ge25519_p1p1_to_p2((__int64)v24, (__int64)v23);
  sub_100415288(v23, v24);
  ge25519_p1p1_to_p2((__int64)v24, (__int64)v23);
  sub_100415288(v23, v24);
  ge25519_p1p1_to_p3(a1, (__int64)v23);
  v19 = 0;
  v20 = 0;
  do
  {
    sub_100415714(v22, v19, (unsigned int)(char)v32[v20]);
    sub_100415388(v23, a1, v22);
    result = ge25519_p1p1_to_p3(a1, (__int64)v23);
    v19 = (unsigned int)(v19 + 1);
    v13 = v20 >= 0x3E;
    v20 += 2LL;
  }
  while ( !v13 );
  return result;
}
