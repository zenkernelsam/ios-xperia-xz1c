// -[DLWSudokuSession continueRead] @ 0x100116748 size=0x6c
void __cdecl -[DLWSudokuSession continueRead](DLWSudokuSession *self, SEL a2)
{
  DLWChainSocket *v3; // x19

  if ( !-[DLWSudokuSession closed](self, "closed") && !-[DLWMuxSession readsPaused](self, "readsPaused") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession socket](self, "socket"));
    -[DLWChainSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
      v3,
      "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
      0,
      0,
      0x4000,
      0,
      -1.0);
    objc_release(v3);
  }
}