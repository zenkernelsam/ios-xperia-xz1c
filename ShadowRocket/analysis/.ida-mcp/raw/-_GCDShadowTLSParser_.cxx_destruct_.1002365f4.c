// -[GCDShadowTLSParser .cxx_destruct] @ 0x1002365f4
void __cdecl -[GCDShadowTLSParser .cxx_destruct](GCDShadowTLSParser *self, SEL a2)
{
  objc_storeStrong((id *)&self->_password, 0);
  objc_storeStrong((id *)&self->preBuffer, 0);
}
