// -[DLWHijackDnsSet .cxx_destruct] @ 0x1000865f4
void __cdecl -[DLWHijackDnsSet .cxx_destruct](DLWHijackDnsSet *self, SEL a2)
{
  objc_storeStrong((id *)&self->_map, 0);
  objc_storeStrong((id *)&self->_set, 0);
}
