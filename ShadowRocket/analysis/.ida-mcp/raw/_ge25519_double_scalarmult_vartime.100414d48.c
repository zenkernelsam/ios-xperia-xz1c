// _ge25519_double_scalarmult_vartime @ 0x100414d48
__int64 __fastcall ge25519_double_scalarmult_vartime(__int64 a1, __int64 a2, __int64 a3)
{
  int64x2_t v5; // q1
  __int64 v6; // x8
  __int64 v7; // x9
  int64x2_t v8; // q1
  __int64 result; // x0
  unsigned int v10; // w8
  __int64 v11; // x21
  unsigned __int64 v12; // x20
  int v13; // w20
  char *v14; // x20
  __int64 v15; // x20
  int64x2_t v17; // [xsp+0h] [xbp-990h]
  int64x2_t v18; // [xsp+10h] [xbp-980h]
  _BYTE v19[160]; // [xsp+20h] [xbp-970h] BYREF
  int64x2_t v20; // [xsp+C0h] [xbp-8D0h] BYREF
  int64x2_t v21; // [xsp+D0h] [xbp-8C0h]
  __int64 v22; // [xsp+E0h] [xbp-8B0h]
  int64x2_t v23; // [xsp+E8h] [xbp-8A8h] BYREF
  int64x2_t v24; // [xsp+F8h] [xbp-898h]
  __int64 v25; // [xsp+108h] [xbp-888h]
  int64x2_t v26; // [xsp+110h] [xbp-880h]
  int64x2_t v27; // [xsp+120h] [xbp-870h]
  __int64 v28; // [xsp+130h] [xbp-860h]
  __int64 v29; // [xsp+138h] [xbp-858h] BYREF
  int64x2_t v30[2]; // [xsp+160h] [xbp-830h] BYREF
  __int64 v31; // [xsp+180h] [xbp-810h]
  int64x2_t v32; // [xsp+188h] [xbp-808h] BYREF
  int64x2_t v33; // [xsp+198h] [xbp-7F8h]
  __int64 v34; // [xsp+1A8h] [xbp-7E8h]
  int64x2_t v35[2]; // [xsp+1B0h] [xbp-7E0h] BYREF
  __int64 v36; // [xsp+1D0h] [xbp-7C0h]
  int64x2_t v37; // [xsp+1D8h] [xbp-7B8h] BYREF
  int64x2_t v38; // [xsp+1E8h] [xbp-7A8h]
  __int64 v39; // [xsp+1F8h] [xbp-798h]
  _OWORD v40[10]; // [xsp+200h] [xbp-790h] BYREF
  _BYTE v41[160]; // [xsp+2A0h] [xbp-6F0h] BYREF
  _BYTE v42[160]; // [xsp+340h] [xbp-650h] BYREF
  _BYTE v43[160]; // [xsp+3E0h] [xbp-5B0h] BYREF
  _BYTE v44[160]; // [xsp+480h] [xbp-510h] BYREF
  _BYTE v45[160]; // [xsp+520h] [xbp-470h] BYREF
  _BYTE v46[160]; // [xsp+5C0h] [xbp-3D0h] BYREF
  __int64 v47; // [xsp+660h] [xbp-330h] BYREF
  _BYTE v48[256]; // [xsp+700h] [xbp-290h] BYREF
  _BYTE v49[256]; // [xsp+800h] [xbp-190h] BYREF
  int64x2_t v50[2]; // [xsp+900h] [xbp-90h] BYREF
  __int64 v51; // [xsp+920h] [xbp-70h]

  sub_1004151A4(v49);
  sub_1004151A4(v48);
  ge25519_p3_to_cached((__int64)v40, a3);
  v5 = *(int64x2_t *)(a3 + 16);
  v20 = *(int64x2_t *)a3;
  v21 = v5;
  v6 = *(_QWORD *)(a3 + 32);
  v23 = *(int64x2_t *)(a3 + 40);
  v24 = *(int64x2_t *)(a3 + 56);
  v7 = *(_QWORD *)(a3 + 72);
  v22 = v6;
  v25 = v7;
  v8 = *(int64x2_t *)(a3 + 96);
  v26 = *(int64x2_t *)(a3 + 80);
  v27 = v8;
  v28 = *(_QWORD *)(a3 + 112);
  sub_100415288(v30, &v20);
  ge25519_p1p1_to_p3((__int64)v19, (__int64)v30);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v40);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  ge25519_p3_to_cached((__int64)v41, (__int64)&v20);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v41);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  ge25519_p3_to_cached((__int64)v42, (__int64)&v20);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v42);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  ge25519_p3_to_cached((__int64)v43, (__int64)&v20);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v43);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  ge25519_p3_to_cached((__int64)v44, (__int64)&v20);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v44);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  ge25519_p3_to_cached((__int64)v45, (__int64)&v20);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v45);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  ge25519_p3_to_cached((__int64)v46, (__int64)&v20);
  ge25519_add((__int64)v30, (__int64)v19, (__int64)v46);
  ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
  result = ge25519_p3_to_cached((__int64)&v47, (__int64)&v20);
  *(_OWORD *)a1 = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  *(_QWORD *)(a1 + 32) = 0;
  *(_QWORD *)(a1 + 40) = 1;
  *(_OWORD *)(a1 + 48) = 0u;
  *(_OWORD *)(a1 + 64) = 0u;
  *(_QWORD *)(a1 + 80) = 1;
  *(_OWORD *)(a1 + 88) = 0u;
  v10 = 255;
  *(_OWORD *)(a1 + 104) = 0u;
  while ( 1 )
  {
    v11 = v10;
    if ( v49[v10] || v48[v10] )
      break;
    --v10;
    if ( !(_DWORD)v11 )
      return result;
  }
  if ( (v10 & 0x80000000) == 0 )
  {
    do
    {
      sub_100415288(v30, a1);
      v12 = (unsigned __int8)v49[v11];
      if ( (char)v49[v11] < 1 )
      {
        if ( (v12 & 0x80) != 0 )
        {
          ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
          ge25519_sub((__int64)v30, (__int64)&v20, (__int64)&v40[10 * ((unsigned __int8)-(char)v12 >> 1)]);
        }
      }
      else
      {
        ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
        ge25519_add((__int64)v30, (__int64)&v20, (__int64)&v40[10 * (unsigned int)(v12 >> 1)]);
      }
      v13 = (char)v48[v11];
      if ( v13 < 1 )
      {
        if ( v13 < 0 )
        {
          ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
          v14 = (char *)&unk_10065B438 + 120 * ((unsigned __int8)-(char)v13 >> 1);
          v30[0] = vaddq_s64(v20, v23);
          v30[1] = vaddq_s64(v21, v24);
          v31 = v22 + v25;
          sub_1004141B4(&v32, &v23, &v20);
          sub_100413E38(v35, v30, v14 + 40);
          sub_100413E38(&v32, &v32, v14);
          sub_100413E38(&v37, v14 + 80, &v29);
          v15 = v28;
          v51 = 2 * v28;
          sub_1004141B4(v30, v35, &v32);
          v32 = vaddq_s64(v32, v35[0]);
          v33 = vaddq_s64(v33, v35[1]);
          v34 += v36;
          v17 = vaddq_s64(v27, v27);
          v18 = vaddq_s64(v26, v26);
          v50[0] = v18;
          v50[1] = v17;
          sub_1004141B4(v35, v50, &v37);
          v37 = vaddq_s64(v37, v18);
          v38 = vaddq_s64(v38, v17);
          v39 += 2 * v15;
        }
      }
      else
      {
        ge25519_p1p1_to_p3((__int64)&v20, (__int64)v30);
        sub_100415388(v30, &v20, (char *)&unk_10065B438 + 120 * ((unsigned __int8)v13 >> 1));
      }
      result = ge25519_p1p1_to_p2(a1, (__int64)v30);
    }
    while ( v11-- > 0 );
  }
  return result;
}
