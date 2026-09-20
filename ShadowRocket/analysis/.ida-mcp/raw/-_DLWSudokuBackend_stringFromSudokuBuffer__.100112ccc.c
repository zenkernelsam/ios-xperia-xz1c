// -[DLWSudokuBackend stringFromSudokuBuffer:] @ 0x100112ccc size=0x5c
id __cdecl -[DLWSudokuBackend stringFromSudokuBuffer:](DLWSudokuBackend *self, SEL a2, sudoku_buf_s *a3)
{
  __CFString *v4; // x20

  if ( a3->var0 )
    v4 = (__CFString *)objc_msgSend(
                         objc_alloc((Class)&OBJC_CLASS___NSString),
                         "initWithBytes:length:encoding:",
                         a3->var2,
                         a3->var0,
                         4);
  else
    v4 = &stru_100735290;
  sudoku_buf_free(a3);
  return objc_autoreleaseReturnValue(v4);
}