// _wa_sudoku_settings_free @ 0x1004b92c8
void __fastcall wa_sudoku_settings_free(_QWORD *a1)
{
  unsigned __int64 *v2; // x0

  if ( a1 )
  {
    v2 = (unsigned __int64 *)a1[5];
    if ( v2 )
    {
      if ( v2 != (unsigned __int64 *)a1[4] )
        wa_sudoku_table_free(v2);
    }
    wa_sudoku_table_free((unsigned __int64 *)a1[4]);
    sub_1004B933C(*a1);
    sub_1004B933C(a1[1]);
    free((void *)a1[2]);
    free((void *)a1[3]);
    sodium_memzero((__int64)a1, 0x38u);
    free(a1);
  }
}
