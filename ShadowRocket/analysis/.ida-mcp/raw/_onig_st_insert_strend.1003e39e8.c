// _onig_st_insert_strend @ 0x1003e39e8
__int64 __fastcall onig_st_insert_strend(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  _QWORD *v8; // x0
  void *v9; // x20
  __int64 v10; // x19

  v8 = malloc(0x10u);
  if ( !v8 )
    return 4294967291LL;
  v9 = v8;
  *v8 = a2;
  v8[1] = a3;
  v10 = onig_st_insert(a1, v8, a4);
  if ( (_DWORD)v10 )
    free(v9);
  return v10;
}
