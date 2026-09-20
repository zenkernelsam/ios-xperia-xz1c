// -[DLWLowSocket setUuid:] @ 0x1000286c8 size=0xc
void __cdecl -[DLWLowSocket setUuid:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_uuid, a3);
}