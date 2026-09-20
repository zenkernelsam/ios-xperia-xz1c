// -[DLWSnellSession setCurrentWrite:] @ 0x10004ca1c size=0x14
void __cdecl -[DLWSnellSession setCurrentWrite:](DLWSnellSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_currentWrite, a3);
}