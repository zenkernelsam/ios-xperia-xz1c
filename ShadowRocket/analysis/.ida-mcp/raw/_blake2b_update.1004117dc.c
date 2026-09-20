// _blake2b_update @ 0x1004117dc
__int64 __fastcall blake2b_update(__int64 a1, char *a2, size_t a3)
{
  size_t v3; // x19
  __int64 v6; // x22
  __int64 v7; // x8
  __int64 v8; // x23
  __int64 v9; // x8
  __int64 v10; // x9
  bool v11; // cf
  __int64 v12; // x9
  __int128 v13; // q1
  __int128 v14; // q1
  __int128 v15; // q1
  __int128 v16; // q1

  if ( a3 )
  {
    v3 = a3;
    v6 = a1 + 96;
    v7 = *(_QWORD *)(a1 + 352);
    while ( 1 )
    {
      v8 = 256 - v7;
      if ( v3 <= 256 - v7 )
        break;
      memcpy((void *)(v6 + v7), a2, 256 - v7);
      *(_QWORD *)(a1 + 352) += v8;
      v10 = *(_QWORD *)(a1 + 64);
      v9 = *(_QWORD *)(a1 + 72);
      v11 = __CFADD__(v10, 128);
      v12 = v10 + 128;
      if ( v11 )
        ++v9;
      *(_QWORD *)(a1 + 64) = v12;
      *(_QWORD *)(a1 + 72) = v9;
      blake2b_compress_ref((__int128 *)a1, (__int64 *)v6);
      v13 = *(_OWORD *)(a1 + 304);
      *(_OWORD *)(v6 + 64) = *(_OWORD *)(a1 + 288);
      *(_OWORD *)(v6 + 80) = v13;
      v14 = *(_OWORD *)(a1 + 336);
      *(_OWORD *)(v6 + 96) = *(_OWORD *)(a1 + 320);
      *(_OWORD *)(v6 + 112) = v14;
      v15 = *(_OWORD *)(a1 + 240);
      *(_OWORD *)v6 = *(_OWORD *)(a1 + 224);
      *(_OWORD *)(v6 + 16) = v15;
      v16 = *(_OWORD *)(a1 + 272);
      *(_OWORD *)(v6 + 32) = *(_OWORD *)(a1 + 256);
      *(_OWORD *)(v6 + 48) = v16;
      v7 = *(_QWORD *)(a1 + 352) - 128LL;
      a2 += v8;
      *(_QWORD *)(a1 + 352) = v7;
      v3 -= v8;
      if ( !v3 )
        return 0;
    }
    memcpy((void *)(v6 + v7), a2, v3);
    *(_QWORD *)(a1 + 352) += v3;
  }
  return 0;
}
