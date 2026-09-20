// _wa_sudoku_table_mode_parse @ 0x1004b8b2c
__int64 __fastcall wa_sudoku_table_mode_parse(const char *a1, int *a2, int *a3, int *a4)
{
  __int64 result; // x0
  const char *v9; // x23
  const char *i; // x22
  int v11; // w8
  signed __int64 v12; // x0
  const char *v13; // x9
  const char *v14; // x8
  int v15; // w10
  int v16; // t1
  signed __int64 v17; // x23
  int v18; // w8
  int v19; // w9
  int v20; // w10
  int v21; // w11

  result = 0;
  if ( a2 && a3 && a4 )
  {
    if ( a1 )
      v9 = a1;
    else
      v9 = "";
    for ( i = v9; ; ++i )
    {
      v11 = *(unsigned __int8 *)i;
      if ( (unsigned int)(v11 - 9) >= 5 && v11 != 32 )
        break;
      ++v9;
    }
    v12 = strlen(i);
    v13 = &i[v12];
    if ( v12 >= 1 )
    {
      v14 = &i[v12];
      while ( 1 )
      {
        v16 = *(unsigned __int8 *)--v14;
        v15 = v16;
        if ( (unsigned int)(v16 - 9) >= 5 && v15 != 32 )
          break;
        v13 = v14;
        if ( v14 <= i )
          goto LABEL_18;
      }
    }
    v14 = v13;
LABEL_18:
    if ( i == v14
      || (v17 = v14 - v9, (unsigned int)sub_1004B8D20(i, v17, "entropy"))
      || (unsigned int)sub_1004B8D20(i, v17, "prefer_entropy") )
    {
      v18 = 0;
      v19 = 0;
      v20 = 0;
      v21 = 0;
LABEL_22:
      *a2 = v21;
      *a3 = v18 | v19;
      *a4 = v18 | v20;
      return 1;
    }
    if ( (unsigned int)sub_1004B8D20(i, v17, "ascii") || (unsigned int)sub_1004B8D20(i, v17, "prefer_ascii") )
    {
      v19 = 0;
      v20 = 0;
      v18 = 1;
      v21 = 1;
      goto LABEL_22;
    }
    if ( (unsigned int)sub_1004B8D20(i, v17, "up_ascii_down_entropy")
      || (unsigned int)sub_1004B8D20(i, v17, "up_prefer_ascii_down_prefer_entropy") )
    {
      v18 = 0;
      v20 = 0;
      v21 = 2;
      v19 = 1;
      goto LABEL_22;
    }
    if ( (unsigned int)sub_1004B8D20(i, v17, "up_entropy_down_ascii")
      || (result = sub_1004B8D20(i, v17, "up_prefer_entropy_down_prefer_ascii"), (_DWORD)result) )
    {
      v18 = 0;
      v19 = 0;
      v21 = 3;
      v20 = 1;
      goto LABEL_22;
    }
  }
  return result;
}
