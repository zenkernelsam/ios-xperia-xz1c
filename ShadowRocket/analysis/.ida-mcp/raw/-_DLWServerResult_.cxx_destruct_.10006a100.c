// -[DLWServerResult .cxx_destruct] @ 0x10006a100
void __cdecl -[DLWServerResult .cxx_destruct](DLWServerResult *self, SEL a2)
{
  objc_storeStrong(&self->_group, 0);
  objc_storeStrong((id *)&self->_server, 0);
}
