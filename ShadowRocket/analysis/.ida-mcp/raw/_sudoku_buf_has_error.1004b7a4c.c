// _sudoku_buf_has_error @ 0x1004b7a4c
__int64 __fastcall sudoku_buf_has_error(__int64 result)
{
  if ( result )
    return (*(unsigned __int8 *)(result + 24) >> 1) & 1;
  return result;
}
