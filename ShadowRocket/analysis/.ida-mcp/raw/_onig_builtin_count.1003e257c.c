// _onig_builtin_count @ 0x1003e257c
__int64 __fastcall onig_builtin_count(__int64 a1)
{
  __int64 v1; // x8
  __int64 v2; // x9
  _OWORD *v3; // x9
  int v4; // t1

  v1 = *(_QWORD *)(*(_QWORD *)(a1 + 72) + 72LL);
  v2 = *(_QWORD *)(v1 + 56) + ((__int64)*(int *)(a1 + 8) << 7);
  v4 = *(_DWORD *)(v2 - 128);
  v3 = (_OWORD *)(v2 - 128);
  if ( v4 != *(_DWORD *)(v1 + 48) )
  {
    v3[6] = 0u;
    v3[7] = 0u;
    v3[4] = 0u;
    v3[5] = 0u;
    v3[2] = 0u;
    v3[3] = 0u;
    *v3 = 0u;
    v3[1] = 0u;
    *(_DWORD *)v3 = *(_DWORD *)(v1 + 48);
  }
  return onig_builtin_total_count();
}
