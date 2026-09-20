// -[DLWSudokuSession setPendingWrites:] @ 0x100116e1c size=0x14
void __cdecl -[DLWSudokuSession setPendingWrites:](DLWSudokuSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendingWrites, a3);
}