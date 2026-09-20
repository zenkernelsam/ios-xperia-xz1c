// _MMDB_get_entry_data_list @ 0x100243220
__int64 __fastcall MMDB_get_entry_data_list(__int64 a1, _QWORD *a2)
{
  void *v4; // x0

  v4 = calloc(1u, 0x30u);
  *a2 = v4;
  if ( v4 )
    return sub_100243274(*(_QWORD *)a1, *(unsigned int *)(a1 + 8), v4, 0);
  else
    return 5;
}
