// -[DLWAnyTLSPadding .cxx_destruct] @ 0x100048bbc
void __cdecl -[DLWAnyTLSPadding .cxx_destruct](DLWAnyTLSPadding *self, SEL a2)
{
  objc_storeStrong((id *)&self->_appBuildVersion, 0);
  objc_storeStrong((id *)&self->_settings, 0);
  objc_storeStrong((id *)&self->_rawScheme, 0);
  objc_storeStrong((id *)&self->_scheme, 0);
}
