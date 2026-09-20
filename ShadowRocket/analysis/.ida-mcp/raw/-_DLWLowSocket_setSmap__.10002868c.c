// -[DLWLowSocket setSmap:] @ 0x10002868c size=0xc
void __cdecl -[DLWLowSocket setSmap:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_smap, a3);
}