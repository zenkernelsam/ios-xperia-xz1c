// _onig_builtin_skip @ 0x1003e255c
__int64 __fastcall onig_builtin_skip(__int64 a1)
{
  unsigned __int64 v1; // x8
  __int64 v2; // x9

  v1 = *(_QWORD *)(a1 + 56);
  v2 = *(_QWORD *)(a1 + 72);
  if ( v1 > *(_QWORD *)(v2 + 104) )
    *(_QWORD *)(v2 + 104) = v1;
  return 0;
}
