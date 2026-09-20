// -[DLWBackend .cxx_destruct] @ 0x1000ada54 size=0x48
void __cdecl -[DLWBackend .cxx_destruct](DLWBackend *self, SEL a2)
{
  objc_storeStrong((id *)&self->_policyFeedback, 0);
  objc_storeStrong((id *)&self->_delegate, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_endpoint, 0);
}