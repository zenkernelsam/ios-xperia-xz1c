// -[DLWDNSQueryCallback .cxx_destruct] @ 0x1000a2810
void __cdecl -[DLWDNSQueryCallback .cxx_destruct](DLWDNSQueryCallback *self, SEL a2)
{
  objc_storeStrong(&self->_block, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
