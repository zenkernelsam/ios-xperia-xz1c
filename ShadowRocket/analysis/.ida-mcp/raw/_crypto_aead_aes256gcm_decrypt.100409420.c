// _crypto_aead_aes256gcm_decrypt @ 0x100409420
__int64 __fastcall crypto_aead_aes256gcm_decrypt(
        char *_X0,
        unsigned __int64 *a2,
        __int64 a3,
        int8x16_t *_X3,
        unsigned __int64 a5,
        __int64 _X5,
        unsigned __int64 a7,
        __int64 a8,
        int8x16_t *a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int64 a17,
        __int64 a18,
        __int64 a19,
        __int64 a20,
        int8x16_t *a21)
{
  __int64 v23; // x23
  int8x16_t *v25; // x24
  char *v27; // x25
  __int64 v35; // x1
  int8x16_t v36; // q0
  int8x16_t v37; // q1
  int8x16_t v38; // q2
  int8x16_t v39; // q3
  int8x16_t v40; // q4
  size_t v41; // x21
  __int64 v42; // x20
  unsigned __int64 v43; // x8
  __int64 v45; // [xsp+8h] [xbp-268h]
  int8x16_t v46; // [xsp+10h] [xbp-260h] BYREF
  __int64 v47; // [xsp+20h] [xbp-250h]
  __int64 v48; // [xsp+28h] [xbp-248h]
  __int64 v49; // [xsp+30h] [xbp-240h]
  __int64 v50; // [xsp+38h] [xbp-238h]
  __int64 v51; // [xsp+40h] [xbp-230h]
  __int64 v52; // [xsp+48h] [xbp-228h]
  __int64 v53; // [xsp+50h] [xbp-220h]
  __int64 v54; // [xsp+58h] [xbp-218h]
  __int64 v55; // [xsp+60h] [xbp-210h]
  __int64 v56; // [xsp+68h] [xbp-208h]
  __int64 v57; // [xsp+70h] [xbp-200h]
  __int64 v58; // [xsp+78h] [xbp-1F8h]
  __int64 v59; // [xsp+80h] [xbp-1F0h]
  __int64 v60; // [xsp+88h] [xbp-1E8h]
  __int64 v61; // [xsp+90h] [xbp-1E0h]
  __int64 v62; // [xsp+98h] [xbp-1D8h]
  __int64 v63; // [xsp+A0h] [xbp-1D0h]
  __int64 v64; // [xsp+A8h] [xbp-1C8h]
  __int128 v65; // [xsp+B0h] [xbp-1C0h]
  __int128 v66; // [xsp+C0h] [xbp-1B0h]
  __int128 v67; // [xsp+D0h] [xbp-1A0h]
  __int128 v68; // [xsp+E0h] [xbp-190h]
  __int64 v69; // [xsp+F0h] [xbp-180h]
  __int64 v70; // [xsp+F8h] [xbp-178h]
  __int64 v71; // [xsp+100h] [xbp-170h]
  __int64 v72; // [xsp+108h] [xbp-168h]
  __int64 v73; // [xsp+110h] [xbp-160h]
  __int64 v74; // [xsp+118h] [xbp-158h]
  __int64 v75; // [xsp+120h] [xbp-150h]
  __int64 v76; // [xsp+128h] [xbp-148h]
  __int64 v77; // [xsp+130h] [xbp-140h]
  __int64 v78; // [xsp+138h] [xbp-138h]
  __int64 v79; // [xsp+140h] [xbp-130h]
  __int64 v80; // [xsp+148h] [xbp-128h]
  __int64 v81; // [xsp+150h] [xbp-120h]
  __int64 v82; // [xsp+158h] [xbp-118h]
  int8x16_t *v83; // [xsp+160h] [xbp-110h]

  v23 = _X5;
  v25 = _X3;
  v27 = _X0;
  __asm
  {
    PRFM            #0x12, [X0]
    PRFM            #2, [X3]
    PRFM            #2, [X5]
  }
  crypto_aead_aes256gcm_beforenm((__int64)&v46, a9);
  _CF = a5 >= 0x10;
  v41 = a5 - 16;
  if ( _CF )
  {
    v42 = crypto_aead_aes256gcm_decrypt_detached_afternm(
            v27,
            v35,
            v25,
            v41,
            (__int64)v25->i64 + v41,
            v23,
            a7,
            a8,
            v36,
            v37,
            v38,
            v39,
            v40,
            &v46,
            v45,
            v46.i64[0],
            v46.i64[1],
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
            v66,
            v67,
            v68,
            v69,
            v70,
            v71,
            v72,
            v73,
            v74,
            v75,
            v76,
            v77,
            v78,
            v79,
            v80,
            v81,
            v82,
            v83);
    if ( !a2 )
      goto LABEL_10;
  }
  else
  {
    v42 = 0xFFFFFFFFLL;
    if ( !a2 )
      goto LABEL_10;
  }
  if ( (_DWORD)v42 )
    v43 = 0;
  else
    v43 = v41;
  *a2 = v43;
LABEL_10:
  sodium_memzero(&v46, 0x200u);
  return v42;
}
