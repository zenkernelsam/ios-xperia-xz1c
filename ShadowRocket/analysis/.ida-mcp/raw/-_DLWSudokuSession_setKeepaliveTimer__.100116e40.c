// -[DLWSudokuSession setKeepaliveTimer:] @ 0x100116e40 size=0x14
void __cdecl -[DLWSudokuSession setKeepaliveTimer:](DLWSudokuSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_keepaliveTimer, a3);
}