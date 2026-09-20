// _wa_sudoku_client_has_failed @ 0x1004b8b10
bool __fastcall wa_sudoku_client_has_failed(__int64 a1)
{
  return !a1 || *(_BYTE *)(a1 + 314) != 0;
}
