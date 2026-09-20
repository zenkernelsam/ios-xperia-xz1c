// _crypto_core_ed25519_scalar_add @ 0x100412c7c
void *__fastcall crypto_core_ed25519_scalar_add(
        _OWORD *a1,
        __int128 *a2,
        __int128 *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int128 a9,
        __int128 a10,
        __int128 a11,
        __int128 a12,
        __int128 a13,
        __int128 a14,
        __int128 a15,
        __int128 a16,
        __int128 a17,
        __int128 a18,
        __int128 a19,
        __int128 a20)
{
  __int128 v21; // q2
  __int128 v22; // q1
  __int128 v23; // q1
  _OWORD v25[4]; // [xsp+0h] [xbp-E0h] BYREF
  __int128 v26; // [xsp+40h] [xbp-A0h] BYREF
  __int128 v27; // [xsp+50h] [xbp-90h]
  __int128 v28; // [xsp+60h] [xbp-80h]
  __int128 v29; // [xsp+70h] [xbp-70h]
  __int128 v30; // [xsp+80h] [xbp-60h] BYREF
  __int128 v31; // [xsp+90h] [xbp-50h]
  __int128 v32; // [xsp+A0h] [xbp-40h]
  __int128 v33; // [xsp+B0h] [xbp-30h]

  v28 = 0u;
  v29 = 0u;
  v21 = a2[1];
  v26 = *a2;
  v27 = v21;
  memset(&v25[2], 0, 32);
  v22 = a3[1];
  v25[0] = *a3;
  v25[1] = v22;
  sodium_add((unsigned __int8 *)&v26, (unsigned __int8 *)v25, 32);
  v30 = v26;
  v31 = v27;
  v32 = v28;
  v33 = v29;
  sc25519_reduce(&v30);
  v23 = v31;
  *a1 = v30;
  a1[1] = v23;
  return sodium_memzero(&v30, 0x40u);
}
