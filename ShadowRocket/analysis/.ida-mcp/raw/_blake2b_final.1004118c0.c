// _blake2b_final @ 0x1004118c0
__int64 __fastcall blake2b_final(
        __int64 a1,
        void *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  unsigned int v10; // w21
  unsigned __int64 v12; // x8
  __int64 v13; // x8
  __int64 v14; // x9
  bool v15; // cf
  __int64 v16; // x9
  size_t v17; // x2
  __int64 v18; // x9
  __int64 v19; // x10
  __int64 v20; // x10
  __int128 v21; // q1
  __int128 v22; // q1
  _OWORD v23[4]; // [xsp+0h] [xbp-70h] BYREF

  if ( (unsigned int)(a3 - 65) <= 0xFFFFFFBF )
    sodium_misuse(a1, (__int64)a2, a3, a4, a5, a6, a7, a8);
  if ( *(_QWORD *)(a1 + 80) )
    return 0xFFFFFFFFLL;
  v10 = a3;
  v12 = *(_QWORD *)(a1 + 352);
  if ( v12 >= 0x81 )
  {
    v14 = *(_QWORD *)(a1 + 64);
    v13 = *(_QWORD *)(a1 + 72);
    v15 = __CFADD__(v14, 128);
    v16 = v14 + 128;
    if ( v15 )
      ++v13;
    *(_QWORD *)(a1 + 64) = v16;
    *(_QWORD *)(a1 + 72) = v13;
    blake2b_compress_ref((__int128 *)a1, (__int64 *)(a1 + 96));
    v17 = *(_QWORD *)(a1 + 352) - 128LL;
    *(_QWORD *)(a1 + 352) = v17;
    memcpy((void *)(a1 + 96), (const void *)(a1 + 224), v17);
    v12 = *(_QWORD *)(a1 + 352);
  }
  v19 = *(_QWORD *)(a1 + 64);
  v18 = *(_QWORD *)(a1 + 72);
  v15 = __CFADD__(v19, v12);
  v20 = v19 + v12;
  if ( v15 )
    ++v18;
  *(_QWORD *)(a1 + 64) = v20;
  *(_QWORD *)(a1 + 72) = v18;
  if ( *(_BYTE *)(a1 + 360) )
    *(_QWORD *)(a1 + 88) = -1;
  *(_QWORD *)(a1 + 80) = -1;
  bzero((void *)(a1 + 96 + v12), 256 - v12);
  blake2b_compress_ref((__int128 *)a1, (__int64 *)(a1 + 96));
  v21 = *(_OWORD *)(a1 + 16);
  v23[0] = *(_OWORD *)a1;
  v23[1] = v21;
  v22 = *(_OWORD *)(a1 + 48);
  v23[2] = *(_OWORD *)(a1 + 32);
  v23[3] = v22;
  memcpy(a2, v23, v10);
  sodium_memzero(a1, 0x40u);
  sodium_memzero(a1 + 96, 0x100u);
  return 0;
}
