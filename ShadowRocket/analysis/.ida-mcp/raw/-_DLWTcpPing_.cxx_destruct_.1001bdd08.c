// -[DLWTcpPing .cxx_destruct] @ 0x1001bdd08
void __cdecl -[DLWTcpPing .cxx_destruct](DLWTcpPing *self, SEL a2)
{
  objc_storeStrong((id *)&self->_asyncSocket, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong(&self->_userData, 0);
  objc_destroyWeak((id *)&self->_delegate);
}
