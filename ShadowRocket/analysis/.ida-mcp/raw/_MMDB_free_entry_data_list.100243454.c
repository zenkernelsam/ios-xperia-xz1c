// _MMDB_free_entry_data_list @ 0x100243454
void __fastcall MMDB_free_entry_data_list(_QWORD *a1)
{
  __int64 v2; // x0

  if ( a1 )
  {
    v2 = a1[5];
    if ( v2 )
      MMDB_free_entry_data_list(v2);
    free(a1);
  }
}
