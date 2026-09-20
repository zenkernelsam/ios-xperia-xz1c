// _onig_region_resize @ 0x1003de168
__int64 __fastcall onig_region_resize(__int64 a1, int a2)
{
  unsigned int v3; // w22
  void *v4; // x0
  bool v5; // zf
  void *v7; // x21
  void *v8; // x0
  bool v9; // zf

  *(_DWORD *)(a1 + 4) = a2;
  if ( a2 <= 10 )
    v3 = 10;
  else
    v3 = a2;
  if ( !*(_DWORD *)a1 )
  {
    v7 = malloc(4LL * v3);
    *(_QWORD *)(a1 + 8) = v7;
    v8 = malloc(4LL * v3);
    *(_QWORD *)(a1 + 16) = v8;
    if ( v7 )
      v9 = v8 == 0;
    else
      v9 = 1;
    if ( !v9 )
      goto LABEL_10;
    return 4294967291LL;
  }
  if ( *(_DWORD *)a1 < (signed int)v3 )
  {
    *(_QWORD *)(a1 + 8) = realloc(*(void **)(a1 + 8), 4LL * v3);
    v4 = realloc(*(void **)(a1 + 16), 4LL * v3);
    *(_QWORD *)(a1 + 16) = v4;
    if ( v4 )
      v5 = *(_QWORD *)(a1 + 8) == 0;
    else
      v5 = 1;
    if ( !v5 )
    {
LABEL_10:
      *(_DWORD *)a1 = v3;
      return 0;
    }
    return 4294967291LL;
  }
  return 0;
}
