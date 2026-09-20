// -[DLWGroupManager .cxx_destruct] @ 0x10010cff0
void __cdecl -[DLWGroupManager .cxx_destruct](DLWGroupManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_groups, 0);
  objc_storeStrong((id *)&self->_url, 0);
}
