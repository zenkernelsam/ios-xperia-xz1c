// -[DLWWidgetManager .cxx_destruct] @ 0x10006a9c4
void __cdecl -[DLWWidgetManager .cxx_destruct](DLWWidgetManager *self, SEL a2)
{
  objc_storeStrong((id *)&self->_servers, 0);
  objc_storeStrong((id *)&self->_source, 0);
  objc_storeStrong(&self->_block, 0);
}
