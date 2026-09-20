// -[DLWLowSocket setRoute:] @ 0x100028678 size=0xc
void __cdecl -[DLWLowSocket setRoute:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_route, a3);
}