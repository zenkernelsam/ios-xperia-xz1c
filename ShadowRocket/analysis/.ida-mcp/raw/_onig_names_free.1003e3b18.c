// _onig_names_free @ 0x1003e3b18
__int64 __fastcall onig_names_free(__int64 a1)
{
  __int64 v2; // x0

  v2 = *(_QWORD *)(a1 + 128);
  if ( v2 )
  {
    onig_st_foreach(v2, sub_1003E5300, 0);
    if ( *(_QWORD *)(a1 + 128) )
      onig_st_free_table();
  }
  *(_QWORD *)(a1 + 128) = 0;
  return 0;
}
