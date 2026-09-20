// _vless_enc_hash256 @ 0x1004cbbfc
unsigned __int8 *__fastcall vless_enc_hash256(char *a1, char *a2, unsigned __int64 a3)
{
  double v6; // d0
  __int64 v7; // x3
  __int64 v8; // x4
  __int64 v9; // x5
  __int64 v10; // x6
  __int64 v11; // x7
  __int64 v12; // x3
  __int64 v13; // x4
  __int64 v14; // x5
  __int64 v15; // x6
  __int64 v16; // x7
  __int128 v18; // [xsp+0h] [xbp-7A0h] BYREF
  __int64 v19; // [xsp+10h] [xbp-790h]
  __int64 v20; // [xsp+18h] [xbp-788h]
  __int128 v21; // [xsp+20h] [xbp-780h]
  __int128 v22; // [xsp+30h] [xbp-770h]
  __int64 v23; // [xsp+40h] [xbp-760h]
  __int128 v24; // [xsp+48h] [xbp-758h]
  __int128 v25; // [xsp+58h] [xbp-748h]
  __int128 v26; // [xsp+68h] [xbp-738h]
  __int128 v27; // [xsp+78h] [xbp-728h]
  __int64 v28; // [xsp+88h] [xbp-718h]
  __int128 v29; // [xsp+90h] [xbp-710h]
  __int128 v30; // [xsp+A0h] [xbp-700h]
  __int64 v31; // [xsp+B0h] [xbp-6F0h]
  __int64 v32; // [xsp+B8h] [xbp-6E8h]
  __int128 v33; // [xsp+C0h] [xbp-6E0h]
  __int128 v34; // [xsp+D0h] [xbp-6D0h]
  __int128 v35; // [xsp+E0h] [xbp-6C0h]
  __int128 v36; // [xsp+F0h] [xbp-6B0h]
  __int128 v37; // [xsp+100h] [xbp-6A0h]
  __int128 v38; // [xsp+110h] [xbp-690h]
  __int16 v39; // [xsp+120h] [xbp-680h]
  char v40; // [xsp+122h] [xbp-67Eh]
  __int128 v41; // [xsp+128h] [xbp-678h]
  __int128 v42; // [xsp+138h] [xbp-668h]
  __int128 v43; // [xsp+148h] [xbp-658h]
  __int128 v44; // [xsp+158h] [xbp-648h]
  __int64 v45; // [xsp+168h] [xbp-638h]
  __int128 v46; // [xsp+170h] [xbp-630h]
  __int128 v47; // [xsp+180h] [xbp-620h]
  char v48; // [xsp+190h] [xbp-610h]
  char v49; // [xsp+191h] [xbp-60Fh]
  __int64 v50; // [xsp+198h] [xbp-608h]
  __int64 v51; // [xsp+1A0h] [xbp-600h]
  __int64 v52; // [xsp+1A8h] [xbp-5F8h]
  __int128 v53; // [xsp+1B0h] [xbp-5F0h]

  v6 = blake3_hasher_init((__int64)&v18);
  blake3_hasher_update(
    &v18,
    a2,
    a3,
    v7,
    v8,
    v9,
    v10,
    v11,
    *(int8x8_t *)&v6,
    v18,
    *((__int64 *)&v18 + 1),
    v19,
    v20,
    v21,
    *((__int64 *)&v21 + 1),
    v22,
    *((__int64 *)&v22 + 1),
    v23,
    (char *)v24,
    *((__int64 *)&v24 + 1),
    v25,
    *((__int64 *)&v25 + 1),
    v26,
    *((__int64 *)&v26 + 1),
    v27,
    *((__int64 *)&v27 + 1),
    v28,
    v29,
    *((__int64 *)&v29 + 1),
    v30,
    *((__int64 *)&v30 + 1),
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
    v46,
    v47,
    v48,
    v49,
    v50,
    v51,
    v52,
    v53);
  return blake3_hasher_finalize(
           (unsigned __int8 *)&v18,
           a1,
           0x20u,
           v12,
           v13,
           v14,
           v15,
           v16,
           v18,
           *((__int64 *)&v18 + 1),
           v19,
           v20,
           v21,
           v22,
           v23,
           v24,
           v25,
           v26,
           v27,
           v28,
           BYTE1(v28),
           v29,
           v30);
}
