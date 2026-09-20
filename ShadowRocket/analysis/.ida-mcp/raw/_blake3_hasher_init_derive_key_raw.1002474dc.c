// _blake3_hasher_init_derive_key_raw @ 0x1002474dc
double __fastcall blake3_hasher_init_derive_key_raw(
        __int64 a1,
        char *a2,
        unsigned __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v9; // x4
  __int64 v10; // x5
  __int64 v11; // x6
  __int64 v12; // x7
  __int128 v13; // q0
  __int128 v14; // q1
  __int128 v16; // [xsp+0h] [xbp-7B0h] BYREF
  __int128 v17; // [xsp+10h] [xbp-7A0h]
  __int128 v18[2]; // [xsp+20h] [xbp-790h] BYREF
  __int64 v19[3]; // [xsp+40h] [xbp-770h]
  __int128 v20[3]; // [xsp+58h] [xbp-758h]
  unsigned __int8 v21; // [xsp+88h] [xbp-728h]
  unsigned __int8 v22; // [xsp+89h] [xbp-727h]
  _BYTE v23[32]; // [xsp+90h] [xbp-720h] BYREF
  __int64 v24; // [xsp+B0h] [xbp-700h]
  __int64 v25; // [xsp+B8h] [xbp-6F8h]
  __int128 v26; // [xsp+C0h] [xbp-6F0h]
  __int128 v27; // [xsp+D0h] [xbp-6E0h]
  __int128 v28; // [xsp+E0h] [xbp-6D0h]
  __int128 v29; // [xsp+F0h] [xbp-6C0h]
  __int128 v30; // [xsp+100h] [xbp-6B0h]
  __int128 v31; // [xsp+110h] [xbp-6A0h]
  __int16 v32; // [xsp+120h] [xbp-690h]
  char v33; // [xsp+122h] [xbp-68Eh]
  __int128 v34; // [xsp+128h] [xbp-688h]
  __int128 v35; // [xsp+138h] [xbp-678h]
  __int128 v36; // [xsp+148h] [xbp-668h]
  __int128 v37; // [xsp+158h] [xbp-658h]
  __int64 v38; // [xsp+168h] [xbp-648h]
  __int128 v39; // [xsp+170h] [xbp-640h]
  __int128 v40; // [xsp+180h] [xbp-630h]
  char v41; // [xsp+190h] [xbp-620h]
  char v42; // [xsp+191h] [xbp-61Fh]
  __int64 v43; // [xsp+198h] [xbp-618h]
  __int64 v44; // [xsp+1A0h] [xbp-610h]
  __int64 v45; // [xsp+1A8h] [xbp-608h]
  __int128 v46; // [xsp+1B0h] [xbp-600h]

  memset(v23, 0, 26);
  v23[26] = 32;
  LOBYTE(v24) = 0;
  blake3_hasher_update(
    v18,
    a2,
    a3,
    a4,
    a5,
    a6,
    a7,
    a8,
    v16,
    *((__int64 *)&v16 + 1),
    v17,
    *((__int64 *)&v17 + 1),
    0xBB67AE856A09E667LL,
    0xA54FF53A3C6EF372LL,
    0x9B05688C510E527FLL,
    0x5BE0CD191F83D9ABLL,
    0xBB67AE856A09E667LL,
    (char *)0xA54FF53A3C6EF372LL,
    0x9B05688C510E527FLL,
    0x5BE0CD191F83D9ABLL,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    *(__int64 *)&v23[8],
    0,
    *(__int64 *)&v23[24],
    v24,
    v25,
    v26,
    v27,
    0,
    v28,
    v29,
    v30,
    v31,
    v32,
    v33,
    v34,
    v35,
    v36,
    v37,
    v38,
    v39,
    v40,
    v41,
    v42,
    v43,
    v44,
    v45,
    v46);
  blake3_hasher_finalize_seek(
    (unsigned __int8 *)v18,
    0,
    (char *)&v16,
    0x20u,
    v9,
    v10,
    v11,
    v12,
    v16,
    *((__int64 *)&v16 + 1),
    v17,
    *((__int64 *)&v17 + 1),
    v18[0],
    v18[1],
    v19[0],
    *(__int128 *)&v19[1],
    v20[0],
    v20[1],
    v20[2],
    v21,
    v22,
    *(__int128 *)v23,
    *(__int128 *)&v23[16]);
  v13 = v16;
  v14 = v17;
  *(_OWORD *)a1 = v16;
  *(_OWORD *)(a1 + 16) = v14;
  *(_OWORD *)(a1 + 32) = v13;
  *(_OWORD *)(a1 + 48) = v14;
  *(_QWORD *)(a1 + 64) = 0;
  *(_OWORD *)(a1 + 72) = 0u;
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_OWORD *)(a1 + 120) = 0u;
  *(_WORD *)(a1 + 136) = 0;
  *(_BYTE *)(a1 + 138) = 64;
  *(_BYTE *)(a1 + 144) = 0;
  return 0.0;
}
