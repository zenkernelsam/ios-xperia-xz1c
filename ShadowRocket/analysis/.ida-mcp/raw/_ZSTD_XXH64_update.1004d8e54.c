// _ZSTD_XXH64_update @ 0x1004d8e54
__int64 __fastcall ZSTD_XXH64_update(__int64 a1, char *__src, size_t __n)
{
  int v3; // w21
  char *v4; // x20
  __int64 v6; // x8
  char *v7; // x21
  __int64 v8; // t2
  unsigned __int64 v9; // x9
  unsigned __int64 v10; // x9
  unsigned __int64 v11; // x10
  unsigned __int64 v12; // x11
  unsigned __int64 v13; // x12
  size_t v14; // x21

  if ( __src )
  {
    v3 = __n;
    v4 = __src;
    *(_QWORD *)a1 += __n;
    v6 = *(unsigned int *)(a1 + 72);
    if ( v6 + __n > 0x1F )
    {
      v7 = &__src[__n];
      if ( (_DWORD)v6 )
      {
        memcpy((void *)(a1 + 40 + v6), __src, (unsigned int)(32 - v6));
        v8 = __ROR8__(*(_QWORD *)(a1 + 16) - 0x3D4D51C2D82B14B1LL * *(_QWORD *)(a1 + 48), 33);
        *(_QWORD *)(a1 + 8) = 0x9E3779B185EBCA87LL
                            * __ROR8__(*(_QWORD *)(a1 + 8) - 0x3D4D51C2D82B14B1LL * *(_QWORD *)(a1 + 40), 33);
        *(_QWORD *)(a1 + 16) = 0x9E3779B185EBCA87LL * v8;
        v9 = 0x9E3779B185EBCA87LL * __ROR8__(*(_QWORD *)(a1 + 32) - 0x3D4D51C2D82B14B1LL * *(_QWORD *)(a1 + 64), 33);
        *(_QWORD *)(a1 + 24) = 0x9E3779B185EBCA87LL
                             * __ROR8__(*(_QWORD *)(a1 + 24) - 0x3D4D51C2D82B14B1LL * *(_QWORD *)(a1 + 56), 33);
        *(_QWORD *)(a1 + 32) = v9;
        v4 += (unsigned int)(32 - *(_DWORD *)(a1 + 72));
        *(_DWORD *)(a1 + 72) = 0;
      }
      if ( v4 + 32 <= v7 )
      {
        v10 = *(_QWORD *)(a1 + 8);
        v11 = *(_QWORD *)(a1 + 16);
        v12 = *(_QWORD *)(a1 + 24);
        v13 = *(_QWORD *)(a1 + 32);
        do
        {
          v10 = 0x9E3779B185EBCA87LL * __ROR8__(v10 - 0x3D4D51C2D82B14B1LL * *(_QWORD *)v4, 33);
          *(_QWORD *)(a1 + 8) = v10;
          v11 = 0x9E3779B185EBCA87LL * __ROR8__(v11 - 0x3D4D51C2D82B14B1LL * *((_QWORD *)v4 + 1), 33);
          *(_QWORD *)(a1 + 16) = v11;
          v12 = 0x9E3779B185EBCA87LL * __ROR8__(v12 - 0x3D4D51C2D82B14B1LL * *((_QWORD *)v4 + 2), 33);
          *(_QWORD *)(a1 + 24) = v12;
          v13 = 0x9E3779B185EBCA87LL * __ROR8__(v13 - 0x3D4D51C2D82B14B1LL * *((_QWORD *)v4 + 3), 33);
          *(_QWORD *)(a1 + 32) = v13;
          v4 += 32;
        }
        while ( v4 <= v7 - 32 );
      }
      if ( v4 < v7 )
      {
        v14 = v7 - v4;
        memcpy((void *)(a1 + 40), v4, v14);
        *(_DWORD *)(a1 + 72) = v14;
      }
    }
    else
    {
      memcpy((void *)(a1 + v6 + 40), __src, __n);
      *(_DWORD *)(a1 + 72) += v3;
    }
  }
  return 0;
}
