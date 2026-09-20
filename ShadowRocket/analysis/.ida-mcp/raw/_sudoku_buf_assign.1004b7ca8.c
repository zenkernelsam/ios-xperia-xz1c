// _sudoku_buf_assign @ 0x1004b7ca8
__int64 __fastcall sudoku_buf_assign(__int64 result, char *a2, unsigned __int64 a3)
{
  __int64 v3; // x20
  char v4; // w8
  char *v6; // x21
  unsigned __int64 v7; // x9
  char *v8; // x10
  char *v9; // x22
  void *__dst; // [xsp+8h] [xbp-28h] BYREF

  if ( result )
  {
    v3 = result;
    v4 = *(_BYTE *)(result + 24);
    if ( (v4 & 2) != 0 )
    {
      return 0;
    }
    else
    {
      v6 = a2;
      if ( !a2 && a3 )
        goto LABEL_5;
      if ( a3 )
      {
        v7 = *(_QWORD *)(result + 16);
        if ( v7 && v7 <= (unsigned __int64)a2 && (v8 = *(char **)(result + 8)) != 0 && (v9 = &a2[-v7], &a2[-v7] < v8) )
        {
          if ( *(_QWORD *)result < (unsigned __int64)v9 || *(_QWORD *)result - (_QWORD)v9 < a3 )
          {
LABEL_5:
            *(_BYTE *)(result + 24) = v4 | 2;
            return 0;
          }
          result = sudoku_buf_replace_space(result, a3, &__dst);
          if ( (_DWORD)result )
          {
            v6 = &v9[*(_QWORD *)(v3 + 16)];
LABEL_18:
            memmove(__dst, v6, a3);
            return 1;
          }
        }
        else
        {
          result = sudoku_buf_replace_space(result, a3, &__dst);
          if ( (_DWORD)result )
            goto LABEL_18;
        }
      }
      else
      {
        return sudoku_buf_replace_space(result, 0, &__dst);
      }
    }
  }
  return result;
}
