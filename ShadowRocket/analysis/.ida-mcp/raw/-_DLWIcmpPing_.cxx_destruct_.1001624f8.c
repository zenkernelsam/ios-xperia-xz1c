// -[DLWIcmpPing .cxx_destruct] @ 0x1001624f8
void __cdecl -[DLWIcmpPing .cxx_destruct](DLWIcmpPing *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_address, 0);
  objc_storeStrong(&self->_userData, 0);
  objc_destroyWeak((id *)&self->_delegate);
}
