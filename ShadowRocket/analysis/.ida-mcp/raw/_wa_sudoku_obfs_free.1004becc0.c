// _wa_sudoku_obfs_free @ 0x1004becc0
void __fastcall wa_sudoku_obfs_free(unsigned __int64 **a1)
{
  if ( a1 )
  {
    if ( *((_DWORD *)a1 + 2) )
      wa_sudoku_table_free(*a1);
    sodium_memzero((__int64)a1, 0x38u);
    free(a1);
  }
}
