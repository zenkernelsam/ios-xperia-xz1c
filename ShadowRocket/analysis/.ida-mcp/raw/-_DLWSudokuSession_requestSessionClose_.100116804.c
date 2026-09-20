// -[DLWSudokuSession requestSessionClose] @ 0x100116804 size=0x4
// attributes: thunk
void __cdecl -[DLWSudokuSession requestSessionClose](DLWSudokuSession *self, SEL a2)
{
  -[DLWMuxSession invalidate](self, "invalidate");
}