// _wa_sudoku_client_encrypt @ 0x1004b89cc
__int64 __fastcall wa_sudoku_client_encrypt(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  if ( a1 && a3 && *(_BYTE *)(a1 + 312) )
    return sub_1004B8300(a1, a2, a3, a4);
  else
    return 0;
}
