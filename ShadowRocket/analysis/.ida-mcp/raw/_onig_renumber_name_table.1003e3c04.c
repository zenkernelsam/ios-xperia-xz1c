// _onig_renumber_name_table @ 0x1003e3c04
__int64 __fastcall onig_renumber_name_table(__int64 a1, __int64 a2)
{
  __int64 v2; // x0

  v2 = *(_QWORD *)(a1 + 128);
  if ( v2 )
    onig_st_foreach(v2, sub_1003E3C30, a2);
  return 0;
}
