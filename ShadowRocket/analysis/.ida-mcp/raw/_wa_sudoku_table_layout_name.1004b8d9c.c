// _wa_sudoku_table_layout_name @ 0x1004b8d9c
const char *__fastcall wa_sudoku_table_layout_name(int a1)
{
  const char *v1; // x8

  v1 = "prefer_ascii";
  if ( a1 != 1 )
    v1 = 0;
  if ( a1 )
    return v1;
  else
    return "prefer_entropy";
}
