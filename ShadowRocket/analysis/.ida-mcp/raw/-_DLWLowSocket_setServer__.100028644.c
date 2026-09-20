// -[DLWLowSocket setServer:] @ 0x100028644 size=0x8
void __cdecl -[DLWLowSocket setServer:](DLWLowSocket *self, SEL a2, id a3)
{
  self->_server = (DLWServer *)a3;
}