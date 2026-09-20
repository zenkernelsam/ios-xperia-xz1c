// _wa_sudoku_parse_server_hello_payload @ 0x1004b9c90
__int64 __fastcall wa_sudoku_parse_server_hello_payload(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  __int128 v5; // q1

  result = 0;
  if ( a2 == 52 && a1 )
  {
    if ( a3 )
    {
      *(_OWORD *)a3 = *(_OWORD *)a1;
      v5 = *(_OWORD *)(a1 + 32);
      *(_OWORD *)(a3 + 16) = *(_OWORD *)(a1 + 16);
      *(_OWORD *)(a3 + 32) = v5;
      *(_DWORD *)(a3 + 48) = bswap32(*(_DWORD *)(a1 + 48));
      return 1;
    }
  }
  return result;
}
