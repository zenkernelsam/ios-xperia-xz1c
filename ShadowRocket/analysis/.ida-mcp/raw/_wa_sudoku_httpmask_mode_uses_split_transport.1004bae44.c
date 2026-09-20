// _wa_sudoku_httpmask_mode_uses_split_transport @ 0x1004bae44
bool __fastcall wa_sudoku_httpmask_mode_uses_split_transport(int a1)
{
  return a1 == 4 || (a1 & 0xFFFFFFFE) == 2;
}
