// -[DLWCloakTLS .cxx_destruct] @ 0x10014061c
void __cdecl -[DLWCloakTLS .cxx_destruct](DLWCloakTLS *self, SEL a2)
{
  objc_storeStrong((id *)&self->_obfs, 0);
  objc_storeStrong((id *)&self->_data, 0);
}
