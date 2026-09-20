// _sudoku_buf_cat @ 0x1004b7da0
__int64 __fastcall sudoku_buf_cat(__int64 result, char *a2, unsigned __int64 a3)
{
  _QWORD *v3; // x19
  char v4; // w8
  char *v6; // x21
  unsigned __int64 v7; // x9
  char *v8; // x22
  char v9; // w23
  char *v10; // x10
  int v11; // w8
  void *__dst; // [xsp+8h] [xbp-38h] BYREF

  __dst = 0;
  if ( result )
  {
    v3 = (_QWORD *)result;
    v4 = *(_BYTE *)(result + 24);
    if ( (v4 & 2) != 0 )
      return 0;
    v6 = a2;
    if ( !a2 && a3 )
      goto LABEL_5;
    if ( !a3 )
      return *v3;
    v7 = *(_QWORD *)(result + 16);
    if ( v7 )
    {
      v8 = 0;
      v9 = 1;
      if ( v7 <= (unsigned __int64)a2 )
      {
        v10 = *(char **)(result + 8);
        if ( v10 )
        {
          v8 = &a2[-v7];
          if ( &a2[-v7] >= v10 )
          {
            v8 = 0;
          }
          else
          {
            if ( *(_QWORD *)result < (unsigned __int64)v8 || *(_QWORD *)result - (_QWORD)v8 < a3 )
            {
LABEL_5:
              *(_BYTE *)(result + 24) = v4 | 2;
              return 0;
            }
            v9 = 0;
          }
        }
      }
    }
    else
    {
      v8 = 0;
      v9 = 1;
    }
    v11 = sudoku_buf_add_space(result, a3, &__dst);
    result = 0;
    if ( v11 && __dst )
    {
      if ( (v9 & 1) == 0 )
        v6 = &v8[v3[2]];
      memmove(__dst, v6, a3);
      return *v3;
    }
  }
  return result;
}
