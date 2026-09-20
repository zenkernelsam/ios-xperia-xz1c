// -[DLWCloakSession .cxx_destruct] @ 0x1001776cc size=0x40
void __cdecl -[DLWCloakSession .cxx_destruct](DLWCloakSession *self, SEL a2)
{
  objc_storeStrong((id *)&self->_obfs, 0);
  objc_storeStrong((id *)&self->_socket, 0);
}