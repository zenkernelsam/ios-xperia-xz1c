// _vless_enc_aead_new @ 0x1004c8ec0
_QWORD *__fastcall vless_enc_aead_new(char *a1, unsigned __int64 a2, char *a3, unsigned __int64 a4, int a5)
{
  __int64 v10; // x3
  __int64 v11; // x4
  __int64 v12; // x5
  __int64 v13; // x6
  __int64 v14; // x7
  _QWORD *v15; // x19
  double inited; // d0
  __int64 v17; // x3
  __int64 v18; // x4
  __int64 v19; // x5
  __int64 v20; // x6
  __int64 v21; // x7
  __int64 v22; // x3
  __int64 v23; // x4
  __int64 v24; // x5
  __int64 v25; // x6
  __int64 v26; // x7
  unsigned __int8 *v27; // x0
  __int64 v28; // x0
  __int64 v29; // x20
  __int128 v31; // [xsp+0h] [xbp-7E0h] BYREF
  __int64 v32; // [xsp+10h] [xbp-7D0h]
  __int64 v33; // [xsp+18h] [xbp-7C8h]
  __int128 v34; // [xsp+20h] [xbp-7C0h]
  __int128 v35; // [xsp+30h] [xbp-7B0h]
  __int64 v36; // [xsp+40h] [xbp-7A0h]
  __int128 v37; // [xsp+48h] [xbp-798h]
  __int128 v38; // [xsp+58h] [xbp-788h]
  __int128 v39; // [xsp+68h] [xbp-778h]
  __int128 v40; // [xsp+78h] [xbp-768h]
  __int64 v41; // [xsp+88h] [xbp-758h]
  __int128 v42; // [xsp+90h] [xbp-750h]
  __int128 v43; // [xsp+A0h] [xbp-740h]
  __int64 v44; // [xsp+B0h] [xbp-730h]
  __int64 v45; // [xsp+B8h] [xbp-728h]
  __int128 v46; // [xsp+C0h] [xbp-720h]
  __int128 v47; // [xsp+D0h] [xbp-710h]
  __int128 v48; // [xsp+E0h] [xbp-700h]
  __int128 v49; // [xsp+F0h] [xbp-6F0h]
  __int128 v50; // [xsp+100h] [xbp-6E0h]
  __int128 v51; // [xsp+110h] [xbp-6D0h]
  __int16 v52; // [xsp+120h] [xbp-6C0h]
  char v53; // [xsp+122h] [xbp-6BEh]
  __int128 v54; // [xsp+128h] [xbp-6B8h]
  __int128 v55; // [xsp+138h] [xbp-6A8h]
  __int128 v56; // [xsp+148h] [xbp-698h]
  __int128 v57; // [xsp+158h] [xbp-688h]
  __int64 v58; // [xsp+168h] [xbp-678h]
  __int128 v59; // [xsp+170h] [xbp-670h]
  __int128 v60; // [xsp+180h] [xbp-660h]
  char v61; // [xsp+190h] [xbp-650h]
  char v62; // [xsp+191h] [xbp-64Fh]
  __int64 v63; // [xsp+198h] [xbp-648h]
  __int64 v64; // [xsp+1A0h] [xbp-640h]
  __int64 v65; // [xsp+1A8h] [xbp-638h]
  __int128 v66; // [xsp+1B0h] [xbp-630h]
  char v67[32]; // [xsp+778h] [xbp-68h] BYREF

  v15 = calloc(1u, 0x250u);
  if ( v15 )
  {
    inited = blake3_hasher_init_derive_key_raw((__int64)&v31, a1, a2, v10, v11, v12, v13, v14);
    blake3_hasher_update(
      &v31,
      a3,
      a4,
      v17,
      v18,
      v19,
      v20,
      v21,
      *(int8x8_t *)&inited,
      v31,
      *((__int64 *)&v31 + 1),
      v32,
      v33,
      v34,
      *((__int64 *)&v34 + 1),
      v35,
      *((__int64 *)&v35 + 1),
      v36,
      (char *)v37,
      *((__int64 *)&v37 + 1),
      v38,
      *((__int64 *)&v38 + 1),
      v39,
      *((__int64 *)&v39 + 1),
      v40,
      *((__int64 *)&v40 + 1),
      v41,
      v42,
      *((__int64 *)&v42 + 1),
      v43,
      *((__int64 *)&v43 + 1),
      v44,
      v45,
      v46,
      v47,
      v48,
      v49,
      v50,
      v51,
      v52,
      v53,
      v54,
      v55,
      v56,
      v57,
      v58,
      v59,
      v60,
      v61,
      v62,
      v63,
      v64,
      v65,
      v66);
    v27 = blake3_hasher_finalize(
            (unsigned __int8 *)&v31,
            v67,
            0x20u,
            v22,
            v23,
            v24,
            v25,
            v26,
            v31,
            *((__int64 *)&v31 + 1),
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
            BYTE1(v41),
            v42,
            v43);
    if ( a5 )
      v28 = -[DLWKcpAes256GcmBlockCrypt aeadAlgorithm]_0();
    else
      v28 = sub_1002AC688(v27);
    v29 = v28;
    sub_10026538C(v15);
    if ( (unsigned int)sub_10026544C(v15, v29, v67, 32, 0, 0) )
    {
      v15[72] = 0;
      v15[73] = &_mh_execute_header;
    }
    else
    {
      free(v15);
      return 0;
    }
  }
  return v15;
}
