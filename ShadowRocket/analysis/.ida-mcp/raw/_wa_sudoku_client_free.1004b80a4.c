// _wa_sudoku_client_free @ 0x1004b80a4
void __fastcall wa_sudoku_client_free(__int64 *a1)
{
  __int64 v2; // x20
  rsize_t v3; // x0
  rsize_t v4; // x0

  if ( a1 )
  {
    wa_sudoku_obfs_free((_DWORD *)a1[18]);
    wa_sudoku_obfs_free((_DWORD *)a1[17]);
    sub_1004B8158(a1 + 27);
    sub_1004B8158(a1 + 23);
    sub_1004B8158(a1 + 19);
    v2 = a1[1];
    if ( v2 )
    {
      v3 = strlen((const char *)a1[1]);
      if ( v3 )
        sodium_memzero(v2, v3);
    }
    if ( *a1 )
    {
      v4 = strlen((const char *)*a1);
      if ( v4 )
        sodium_memzero(*a1, v4);
    }
    free((void *)a1[1]);
    free((void *)*a1);
    wa_sudoku_record_clear((__int64)(a1 + 2));
    sodium_memzero((__int64)a1, 0x140u);
    free(a1);
  }
}
