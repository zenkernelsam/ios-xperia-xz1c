// -[DLWLowSocket setNameservers:] @ 0x1000286a0 size=0xc
void __cdecl -[DLWLowSocket setNameservers:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_nameservers, a3);
}