// -[DLWSudokuSession resetUnexpectedStream:] @ 0x100115f7c size=0xc4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSudokuSession resetUnexpectedStream:](DLWSudokuSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  id v5; // x20
  _OWORD v6[2]; // [xsp+0h] [xbp-30h] BYREF

  v3 = *(_QWORD *)&a3;
  memset(v6, 0, sizeof(v6));
  if ( (unsigned int)sudoku_buf_alloc(v6, 33)
    && (unsigned int)wa_sudoku_mux_write_frame(v6, 4, v3, "unexpected open", 15)
    && (unsigned int)wa_sudoku_mux_write_frame(v6, 3, v3, 0, 0) )
  {
    v5 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v6));
    -[DLWSudokuSession writeMuxPlaintext:tag:](self, "writeMuxPlaintext:tag:", v5, 0);
    objc_release(v5);
  }
  else
  {
    sudoku_buf_free(v6);
    -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", CFSTR("encode sudoku mux reset failed"));
  }
}