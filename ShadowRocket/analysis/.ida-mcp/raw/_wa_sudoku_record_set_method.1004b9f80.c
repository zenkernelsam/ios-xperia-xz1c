// _wa_sudoku_record_set_method @ 0x1004b9f80
__int64 __fastcall wa_sudoku_record_set_method(__int64 result, unsigned int a2)
{
  char v2; // w20
  __int64 v3; // x19

  if ( result )
  {
    v2 = a2;
    v3 = result;
    if ( a2 < 2 )
    {
      sub_1004B9DBC(result);
LABEL_8:
      *(_BYTE *)(v3 + 109) = v2;
      return 1;
    }
    if ( a2 != 2 )
      return 0;
    result = sub_1004B9FDC(result);
    if ( (_DWORD)result )
    {
      v2 = 2;
      goto LABEL_8;
    }
  }
  return result;
}
