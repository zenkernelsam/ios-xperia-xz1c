// _wireguard_xsalsa20poly1305_decrypt @ 0x1003a3150
__int64 __fastcall wireguard_xsalsa20poly1305_decrypt(
        _BYTE *a1,
        int8x16_t *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5)
{
  unsigned __int64 v5; // x20
  __int64 v6; // x21
  int8x16_t *v10; // x22
  uint8x16_t v11; // q0
  int8x16_t v12; // q1
  int8x16_t v13; // q0
  int8x16_t v14; // q0
  unsigned __int32 v15; // w8
  unsigned __int64 v16; // x8
  __int64 v17; // x9
  char *v18; // x10
  int8x16_t *v19; // x11
  _BYTE *v20; // x12
  char v21; // w13
  __int8 v22; // t1
  char v23; // t1
  unsigned __int64 v24; // x20
  __int8 *v25; // x22
  _BYTE *v26; // x19
  __int64 v27; // x23
  __int64 v28; // x9
  __int64 v29; // x8
  _BYTE v31[64]; // [xsp+0h] [xbp-160h] BYREF
  int8x16_t v32; // [xsp+40h] [xbp-120h] BYREF
  _OWORD v33[2]; // [xsp+50h] [xbp-110h] BYREF
  _OWORD v34[2]; // [xsp+70h] [xbp-F0h] BYREF
  __int64 v35; // [xsp+90h] [xbp-D0h] BYREF
  int v36; // [xsp+B0h] [xbp-B0h] BYREF
  __int128 v37; // [xsp+B4h] [xbp-ACh]
  int v38; // [xsp+C4h] [xbp-9Ch]
  __int64 v39; // [xsp+C8h] [xbp-98h]
  __int64 v40; // [xsp+D0h] [xbp-90h]
  int v41; // [xsp+D8h] [xbp-88h]
  __int128 v42; // [xsp+DCh] [xbp-84h]
  int v43; // [xsp+ECh] [xbp-74h]
  _OWORD v44[2]; // [xsp+F0h] [xbp-70h] BYREF

  v5 = a3 - 16;
  if ( a3 < 0x10 )
    return 0;
  sub_1003A2ACC(v44, a4, a5);
  v37 = v44[0];
  v39 = *(_QWORD *)(a4 + 16);
  v36 = 1634760805;
  v38 = 857760878;
  v40 = 0;
  v42 = v44[1];
  v41 = 2036477234;
  v43 = 1797285236;
  sub_1003A2EA8(v34, &v36);
  v33[0] = v34[0];
  v33[1] = v34[1];
  v10 = a2 + 1;
  sub_1003A30C8(&v32, &a2[1], v5, v33);
  v11 = (uint8x16_t)veorq_s8(*a2, v32);
  v12 = (int8x16_t)vmovl_high_u8(v11);
  v13 = (int8x16_t)vmovl_u8(*(uint8x8_t *)v11.i8);
  v14 = (int8x16_t)vmovl_u16((uint16x4_t)vorr_s8(
                                           vorr_s8(*(int8x8_t *)v13.i8, *(int8x8_t *)v12.i8),
                                           vorr_s8(
                                             (int8x8_t)*(_OWORD *)&vextq_s8(v13, v13, 8u),
                                             (int8x8_t)*(_OWORD *)&vextq_s8(v12, v12, 8u))));
  *(int8x8_t *)v14.i8 = vorr_s8(*(int8x8_t *)v14.i8, (int8x8_t)*(_OWORD *)&vextq_s8(v14, v14, 8u));
  v15 = (v14.i32[0] | v14.i32[1]) - 1;
  v6 = (v15 >> 8) & 1;
  if ( (v15 & 0x100) != 0 )
  {
    v16 = 32;
    if ( v5 < 0x20 )
      v16 = v5;
    if ( v5 )
    {
      if ( v16 <= 1 )
        v17 = 1;
      else
        v17 = v16;
      v18 = (char *)&v35;
      v19 = v10;
      v20 = a1;
      do
      {
        v22 = v19->i8[0];
        v19 = (int8x16_t *)((char *)v19 + 1);
        v21 = v22;
        v23 = *v18++;
        *v20++ = v23 ^ v21;
        --v17;
      }
      while ( v17 );
    }
    v24 = v5 - v16;
    if ( v24 )
    {
      v25 = &v10->i8[v16];
      v26 = &a1[v16];
      v27 = 1;
      do
      {
        v40 = v27;
        sub_1003A2EA8(v31, &v36);
        v28 = 0;
        if ( v24 >= 0x40 )
          v29 = 64;
        else
          v29 = v24;
        do
        {
          v26[v28] = v31[v28] ^ v25[v28];
          ++v28;
        }
        while ( v29 != v28 );
        v26 += v29;
        v25 += v29;
        ++v27;
        v24 -= v29;
      }
      while ( v24 );
    }
  }
  return v6;
}
