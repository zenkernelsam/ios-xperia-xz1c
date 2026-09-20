// _onig_new @ 0x1003d6e64
__int64 __fastcall onig_new(void ***a1, __int64 a2, __int64 a3, int a4, __int64 a5, __int64 a6, _QWORD *a7)
{
  void **v14; // x0
  __int64 v15; // x20
  void **v16; // x0
  void **v18; // x21

  v14 = (void **)malloc(0x1C8u);
  *a1 = v14;
  if ( !v14 )
    return 4294967291LL;
  v15 = onig_reg_init((__int64)v14, a4, OnigDefaultCaseFoldFlag, a5, a6);
  v16 = *a1;
  if ( !(_DWORD)v15 )
  {
    v15 = onig_compile((__int64)v16, a2, a3, a7);
    if ( !(_DWORD)v15 )
      return v15;
    v18 = *a1;
    if ( !*a1 )
      goto LABEL_4;
    onig_free_body(*a1);
    v16 = v18;
  }
  free(v16);
LABEL_4:
  *a1 = 0;
  return v15;
}
