// _wa_sudoku_normalize_padding @ 0x1004b8dc0
__int64 __fastcall wa_sudoku_normalize_padding(__int64 result, int a2, int *a3, int *a4)
{
  int v4; // w9
  int v5; // w8

  if ( (int)(result & ~((int)result >> 31)) >= 100 )
    v4 = 100;
  else
    v4 = result & ~((int)result >> 31);
  if ( v4 <= a2 )
    v5 = a2;
  else
    v5 = v4;
  if ( v5 >= 100 )
    v5 = 100;
  if ( a3 )
    *a3 = v4;
  if ( a4 )
    *a4 = v5;
  return result;
}
