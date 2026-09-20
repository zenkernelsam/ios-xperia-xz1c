// -[DLWHostRecord .cxx_destruct] @ 0x1000194e0
void __cdecl -[DLWHostRecord .cxx_destruct](DLWHostRecord *self, SEL a2)
{
  objc_storeStrong((id *)&self->_value, 0);
  objc_storeStrong((id *)&self->_ptr, 0);
  objc_storeStrong((id *)&self->_servers, 0);
  objc_storeStrong((id *)&self->_items6, 0);
  objc_storeStrong((id *)&self->_items, 0);
}
