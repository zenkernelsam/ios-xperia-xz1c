// _vless_enc_derive_key @ 0x1004cbb64
unsigned __int8 *__fastcall vless_enc_derive_key(
        char *a1,
        unsigned __int64 a2,
        char *a3,
        char *a4,
        unsigned __int64 a5)
{
  double inited; // d0
  __int64 v10; // x3
  __int64 v11; // x4
  __int64 v12; // x5
  __int64 v13; // x6
  __int64 v14; // x7
  __int64 v15; // x3
  __int64 v16; // x4
  __int64 v17; // x5
  __int64 v18; // x6
  __int64 v19; // x7
  __int128 v21; // [xsp+0h] [xbp-7B0h] BYREF
  __int64 v22; // [xsp+10h] [xbp-7A0h]
  __int64 v23; // [xsp+18h] [xbp-798h]
  __int128 v24; // [xsp+20h] [xbp-790h]
  __int128 v25; // [xsp+30h] [xbp-780h]
  __int64 v26; // [xsp+40h] [xbp-770h]
  __int128 v27; // [xsp+48h] [xbp-768h]
  __int128 v28; // [xsp+58h] [xbp-758h]
  __int128 v29; // [xsp+68h] [xbp-748h]
  __int128 v30; // [xsp+78h] [xbp-738h]
  __int64 v31; // [xsp+88h] [xbp-728h]
  __int128 v32; // [xsp+90h] [xbp-720h]
  __int128 v33; // [xsp+A0h] [xbp-710h]
  __int64 v34; // [xsp+B0h] [xbp-700h]
  __int64 v35; // [xsp+B8h] [xbp-6F8h]
  __int128 v36; // [xsp+C0h] [xbp-6F0h]
  __int128 v37; // [xsp+D0h] [xbp-6E0h]
  __int128 v38; // [xsp+E0h] [xbp-6D0h]
  __int128 v39; // [xsp+F0h] [xbp-6C0h]
  __int128 v40; // [xsp+100h] [xbp-6B0h]
  __int128 v41; // [xsp+110h] [xbp-6A0h]
  __int16 v42; // [xsp+120h] [xbp-690h]
  char v43; // [xsp+122h] [xbp-68Eh]
  __int128 v44; // [xsp+128h] [xbp-688h]
  __int128 v45; // [xsp+138h] [xbp-678h]
  __int128 v46; // [xsp+148h] [xbp-668h]
  __int128 v47; // [xsp+158h] [xbp-658h]
  __int64 v48; // [xsp+168h] [xbp-648h]
  __int128 v49; // [xsp+170h] [xbp-640h]
  __int128 v50; // [xsp+180h] [xbp-630h]
  char v51; // [xsp+190h] [xbp-620h]
  char v52; // [xsp+191h] [xbp-61Fh]
  __int64 v53; // [xsp+198h] [xbp-618h]
  __int64 v54; // [xsp+1A0h] [xbp-610h]
  __int64 v55; // [xsp+1A8h] [xbp-608h]
  __int128 v56; // [xsp+1B0h] [xbp-600h]

  inited = blake3_hasher_init_derive_key((__int64)&v21, a3);
  blake3_hasher_update(
    &v21,
    a4,
    a5,
    v10,
    v11,
    v12,
    v13,
    v14,
    *(int8x8_t *)&inited,
    v21,
    *((__int64 *)&v21 + 1),
    v22,
    v23,
    v24,
    *((__int64 *)&v24 + 1),
    v25,
    *((__int64 *)&v25 + 1),
    v26,
    (char *)v27,
    *((__int64 *)&v27 + 1),
    v28,
    *((__int64 *)&v28 + 1),
    v29,
    *((__int64 *)&v29 + 1),
    v30,
    *((__int64 *)&v30 + 1),
    v31,
    v32,
    *((__int64 *)&v32 + 1),
    v33,
    *((__int64 *)&v33 + 1),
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
    v56);
  return blake3_hasher_finalize(
           (unsigned __int8 *)&v21,
           a1,
           a2,
           v15,
           v16,
           v17,
           v18,
           v19,
           v21,
           *((__int64 *)&v21 + 1),
           v22,
           v23,
           v24,
           v25,
           v26,
           v27,
           v28,
           v29,
           v30,
           v31,
           BYTE1(v31),
           v32,
           v33);
}
