// -[DLWServer sudoku_config] @ 0x1001153e8
id __cdecl -[DLWServer sudoku_config](DLWServer *self, SEL a2)
{
  DLWSudokuConfig *v3; // x20

  v3 = (DLWSudokuConfig *)objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_1008016A0));
  if ( !v3 )
  {
    v3 = -[DLWSudokuConfig initWithServer:](objc_alloc(&OBJC_CLASS___DLWSudokuConfig), "initWithServer:", self);
    objc_setAssociatedObject(self, &unk_1008016A0, v3, (void *)0x301);
  }
  return objc_autoreleaseReturnValue(v3);
}
