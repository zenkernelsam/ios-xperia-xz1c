// -[DLWLwipContext .cxx_destruct] @ 0x1001ab2ac
void __cdecl -[DLWLwipContext .cxx_destruct](DLWLwipContext *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queue, 0);
  objc_destroyWeak((id *)&self->_outputDelegate);
  objc_storeStrong((id *)&self->_IPv6Address, 0);
  objc_storeStrong((id *)&self->_IPv4Address, 0);
}
