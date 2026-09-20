// _ssh_bcrypt_pbkdf @ 0x1003fcd24
__int64 __fastcall ssh_bcrypt_pbkdf(
        __int64 a1,
        __int64 a2,
        const void *a3,
        size_t a4,
        __int64 a5,
        unsigned __int64 a6,
        unsigned int a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int128 a13,
        __int128 a14,
        __int128 a15,
        __int128 a16,
        __int64 a17,
        __int64 a18,
        __int64 a19,
        __int64 a20,
        __int64 a21,
        __int64 a22,
        __int64 a23,
        __int64 a24,
        __int64 a25)
{
  __int64 result; // x0
  size_t v27; // x23
  char *v33; // x0
  unsigned __int64 v34; // x27
  char *v35; // x0
  unsigned int v36; // w25
  unsigned int v37; // w24
  unsigned __int64 v38; // x22
  int v39; // w23
  __int64 i; // x8
  unsigned __int64 v41; // x9
  unsigned __int64 v42; // x10
  unsigned __int64 v43; // x11
  unsigned __int64 v44; // [xsp+8h] [xbp-138h]
  size_t v45; // [xsp+10h] [xbp-130h]
  char *v46; // [xsp+18h] [xbp-128h]
  _OWORD v47[2]; // [xsp+20h] [xbp-120h] BYREF
  _OWORD v48[2]; // [xsp+40h] [xbp-100h]
  _BYTE v49[64]; // [xsp+60h] [xbp-E0h] BYREF
  _BYTE v50[64]; // [xsp+A0h] [xbp-A0h] BYREF

  result = 0xFFFFFFFFLL;
  if ( a6 - 1025 >= 0xFFFFFFFFFFFFFC00LL )
  {
    v27 = a4;
    if ( a4 )
    {
      if ( a2 && a7 )
      {
        v33 = (char *)calloc(1u, a4 + 4);
        if ( v33 )
        {
          v34 = (a6 + 31) >> 5;
          v44 = a6 + v34 - 1;
          v46 = v33;
          memcpy(v33, a3, v27);
          sub_1002EA36C(a1, a2, v50);
          v35 = v46;
          v36 = 0;
          v37 = 1;
          v38 = a6;
          v45 = v27;
          do
          {
            *(_DWORD *)&v35[v27] = bswap32(v37);
            sub_1002EA36C(v35, v27 + 4, v49);
            sub_1003FCF1C(v50, v49, v47);
            v48[0] = v47[0];
            v48[1] = v47[1];
            if ( a7 >= 2 )
            {
              v39 = 1;
              do
              {
                sub_1002EA36C(v47, 32, v49);
                sub_1003FCF1C(v50, v49, v47);
                for ( i = 0; i != 2; ++i )
                  v48[i] = veorq_s8((int8x16_t)v48[i], (int8x16_t)v47[i]);
                ++v39;
              }
              while ( v39 != a7 );
            }
            v41 = v44 / v34;
            if ( v44 / v34 >= v38 )
              v41 = v38;
            v35 = v46;
            if ( v34 <= v44 )
            {
              v42 = 0;
              v43 = v36;
              do
              {
                if ( v43 < a6 )
                  *(_BYTE *)(a5 + v43) = *((_BYTE *)v48 + v42);
                ++v42;
                v43 += v34;
              }
              while ( v42 < v41 );
            }
            ++v37;
            ++v36;
            v38 -= v41;
            v27 = v45;
          }
          while ( v38 );
          free(v46);
          return 0;
        }
        else
        {
          return 0xFFFFFFFFLL;
        }
      }
    }
  }
  return result;
}
