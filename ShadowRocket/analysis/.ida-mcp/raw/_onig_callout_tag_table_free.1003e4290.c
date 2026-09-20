// _onig_callout_tag_table_free @ 0x1003e4290
__int64 __fastcall onig_callout_tag_table_free(__int64 a1)
{
  if ( a1 )
  {
    onig_st_foreach(a1, sub_1003E53F0, 0);
    onig_st_free_table(a1);
  }
  return 0;
}
