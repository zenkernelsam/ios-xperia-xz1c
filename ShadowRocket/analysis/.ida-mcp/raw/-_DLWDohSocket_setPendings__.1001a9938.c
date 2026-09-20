// -[DLWDohSocket setPendings:] @ 0x1001a9938 size=0x14
void __cdecl -[DLWDohSocket setPendings:](DLWDohSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendings, a3);
}