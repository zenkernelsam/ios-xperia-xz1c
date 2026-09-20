// -[DLWSudokuSession closeStreamWithId:isDatagram:] @ 0x100115ae4 size=0x108
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSudokuSession closeStreamWithId:isDatagram:](
        DLWSudokuSession *self,
        SEL a2,
        unsigned int a3,
        bool a4)
{
  __int64 v5; // x21
  NSMutableIndexSet *v7; // x22
  __int64 v8; // x20
  unsigned int v9; // w23
  id v10; // x21
  NSMutableIndexSet *v11; // x22
  _OWORD v12[2]; // [xsp+0h] [xbp-50h] BYREF

  v5 = *(_QWORD *)&a3;
  if ( !-[DLWSudokuSession closed](self, "closed") && !a4 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
    v8 = (unsigned int)v5;
    v9 = (unsigned int)-[NSMutableIndexSet containsIndex:](v7, "containsIndex:", (unsigned int)v5);
    objc_release(v7);
    if ( v9 )
    {
      memset(v12, 0, sizeof(v12));
      if ( (unsigned int)wa_sudoku_mux_write_frame(v12, 3, v5, 0, 0) )
      {
        v10 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v12));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
        -[NSMutableIndexSet addIndex:](v11, "addIndex:", v8);
        objc_release(v11);
        -[DLWSudokuSession writeMuxPlaintext:tag:](self, "writeMuxPlaintext:tag:", v10, -v8);
        objc_release(v10);
      }
      else
      {
        sudoku_buf_free(v12);
        -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", CFSTR("encode sudoku mux close failed"));
      }
    }
  }
}