// _ZSTD_compressEnd_public @ 0x1004dadfc
unsigned __int64 __fastcall ZSTD_compressEnd_public(int *a1, __int64 a2, __int64 a3, int a4, size_t a5)
{
  unsigned __int64 result; // x0
  unsigned __int64 v9; // x20
  int v10; // w8
  char *v11; // x21
  unsigned __int64 v12; // x22
  char *v13; // x8
  char *v14; // x23
  bool v15; // cf
  __int64 v16; // x8

  result = sub_1004D9CE4((int)a1, a2, a3, a4, a5);
  v9 = result;
  if ( result <= 0xFFFFFFFFFFFFFF88LL )
  {
    v10 = *a1;
    if ( !*a1 )
      return -60;
    v11 = (char *)(a2 + result);
    v12 = a3 - result;
    if ( v10 == 3 )
    {
      v14 = v11;
    }
    else
    {
      if ( v10 == 1 )
      {
        result = sub_1004DB2F0(v11, v12, a1 + 60, 0, 0);
        if ( result > 0xFFFFFFFFFFFFFF88LL )
          return result;
        v12 -= result;
        v13 = &v11[result];
        *a1 = 2;
      }
      else
      {
        v13 = v11;
      }
      v15 = v12 >= 3;
      v12 -= 3LL;
      if ( !v15 )
        return -70;
      *(_WORD *)v13 = 1;
      v13[2] = 0;
      v14 = v13 + 3;
    }
    if ( a1[69] )
    {
      if ( v12 < 4 )
        return -70;
      *(_DWORD *)v14 = ZSTD_XXH64_digest((_QWORD *)a1 + 101);
      v14 += 4;
    }
    *a1 = 0;
    result = v14 - v11;
    if ( (unsigned __int64)(v14 - v11) <= 0xFFFFFFFFFFFFFF88LL )
    {
      v16 = *((_QWORD *)a1 + 98);
      if ( v16 && v16 != *((_QWORD *)a1 + 99) + 1LL )
        return -72;
      else
        result += v9;
    }
  }
  return result;
}
