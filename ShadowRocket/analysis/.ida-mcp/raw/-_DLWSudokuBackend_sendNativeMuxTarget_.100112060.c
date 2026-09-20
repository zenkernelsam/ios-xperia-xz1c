// -[DLWSudokuBackend sendNativeMuxTarget] @ 0x100112060 size=0x90
bool __cdecl -[DLWSudokuBackend sendNativeMuxTarget](DLWSudokuBackend *self, SEL a2)
{
  id v3; // x19
  DLWBackendDelegate *v4; // x20
  bool v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend encodedTargetAddress](self, "encodedTargetAddress"));
  if ( objc_msgSend(v3, "length") )
  {
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 8);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v4, "writeProxyWithData:startWriting:", v3, 0);
    objc_release(v4);
    v5 = 1;
  }
  else
  {
    v5 = -[DLWSudokuBackend markFailed](self, "markFailed");
  }
  objc_release(v3);
  return v5;
}