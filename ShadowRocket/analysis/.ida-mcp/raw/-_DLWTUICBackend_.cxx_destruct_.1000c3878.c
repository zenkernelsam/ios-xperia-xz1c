// -[DLWTUICBackend .cxx_destruct] @ 0x1000c3878 size=0x40
void __cdecl -[DLWTUICBackend .cxx_destruct](DLWTUICBackend *self, SEL a2)
{
  objc_storeStrong((id *)&self->_payloads, 0);
  objc_storeStrong((id *)&self->_message, 0);
}