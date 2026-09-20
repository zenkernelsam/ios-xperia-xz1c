// -[DLWMitmItem .cxx_destruct] @ 0x1000d62d8
void __cdecl -[DLWMitmItem .cxx_destruct](DLWMitmItem *self, SEL a2)
{
  objc_storeStrong((id *)&self->_certSubject, 0);
  objc_storeStrong((id *)&self->_passphrase, 0);
}
