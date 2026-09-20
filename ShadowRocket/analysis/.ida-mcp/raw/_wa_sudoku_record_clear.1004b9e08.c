// _wa_sudoku_record_clear @ 0x1004b9e08
__int64 __fastcall wa_sudoku_record_clear(__int64 result)
{
  __int64 v1; // x19

  if ( result )
  {
    v1 = result;
    sub_1004B9DBC(result);
    return sodium_memzero(v1, 0x78u);
  }
  return result;
}
