// _argon2_finalize @ 0x10040dd58
__int64 __fastcall argon2_finalize(__int64 result, unsigned int *a2)
{
  __int64 v3; // x20
  __int64 v4; // x22
  __int64 v5; // x23
  __int64 v6; // x8
  unsigned int v7; // w9
  __int64 i; // x10
  __int64 j; // x11
  __int64 k; // x8
  _BYTE __dst[1024]; // [xsp+8h] [xbp-838h] BYREF
  _BYTE v12[1024]; // [xsp+408h] [xbp-438h] BYREF

  if ( result && a2 )
  {
    v3 = result;
    v4 = *(_QWORD *)(*(_QWORD *)a2 + 8LL);
    v5 = a2[8];
    memcpy(__dst, (const void *)(v4 + (v5 << 10) - 1024), sizeof(__dst));
    v6 = a2[9];
    if ( (unsigned int)v6 >= 2 )
    {
      v7 = 2 * v5 - 1;
      for ( i = 1; i != v6; ++i )
      {
        for ( j = 0; j != 1024; j += 8 )
          *(_QWORD *)&__dst[j] ^= *(_QWORD *)(v4 + ((unsigned __int64)v7 << 10) + j);
        v7 += v5;
      }
    }
    for ( k = 0; k != 1024; k += 8 )
      *(_QWORD *)&v12[k] = *(_QWORD *)&__dst[k];
    blake2b_long(*(_QWORD *)v3, *(unsigned int *)(v3 + 8), v12, 1024);
    sodium_memzero((__int64)__dst, 0x400u);
    sodium_memzero((__int64)v12, 0x400u);
    return sub_10040DE8C(a2, *(unsigned int *)(v3 + 92));
  }
  return result;
}
