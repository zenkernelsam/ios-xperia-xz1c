// _crypto_aead_aes256gcm_encrypt_detached @ 0x1004086b0
__int64 __fastcall crypto_aead_aes256gcm_encrypt_detached(
        int8x16_t *_X0,
        int8x16_t *a2,
        _QWORD *a3,
        __int64 _X3,
        size_t a5,
        __int64 _X5,
        unsigned __int64 a7,
        __int64 a8,
        __int64 a9,
        int8x16_t *a10,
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
        __int64 a21,
        int8x16_t *a22)
{
  __int64 v23; // x20
  __int64 v25; // x22
  int8x16_t *v28; // x25
  __int64 v36; // x7
  int8x16_t v37; // q0
  int8x16_t v38; // q1
  int8x16_t v39; // q2
  int8x16_t v40; // q3
  int8x16_t v41; // q4
  int8x16_t v42; // q5
  int8x16_t v43; // q6
  __int64 v44; // x19
  __int128 v46; // [xsp+10h] [xbp-260h] BYREF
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
  __int64 v65; // [xsp+B0h] [xbp-1C0h]
  __int64 v66; // [xsp+B8h] [xbp-1B8h]
  __int64 v67; // [xsp+C0h] [xbp-1B0h]
  __int64 v68; // [xsp+C8h] [xbp-1A8h]
  __int64 v69; // [xsp+D0h] [xbp-1A0h]
  __int64 v70; // [xsp+D8h] [xbp-198h]
  __int64 v71; // [xsp+E0h] [xbp-190h]
  __int64 v72; // [xsp+E8h] [xbp-188h]
  __int64 v73; // [xsp+F0h] [xbp-180h]
  __int128 *v74; // [xsp+F8h] [xbp-178h]

  v23 = _X5;
  v25 = _X3;
  v28 = _X0;
  __asm
  {
    PRFM            #0x12, [X0]
    PRFM            #2, [X3]
    PRFM            #2, [X5]
  }
  crypto_aead_aes256gcm_beforenm((__int64)&v46, a10);
  v44 = crypto_aead_aes256gcm_encrypt_detached_afternm(
          v28,
          a2,
          a3,
          v25,
          a5,
          v23,
          a7,
          v36,
          v37,
          v38,
          v39,
          v40,
          v41,
          v42,
          v43,
          a9,
          &v46,
          v46,
          *((__int64 *)&v46 + 1),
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
          v74);
  sodium_memzero(&v46, 0x200u);
  return v44;
}
