// -[DLWLowSocket setPendings:] @ 0x1000286dc size=0xc
void __cdecl -[DLWLowSocket setPendings:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_pendings, a3);
}