// -[DLWDNSBaseSocket .cxx_destruct] @ 0x1001c0134 size=0x38
void __cdecl -[DLWDNSBaseSocket .cxx_destruct](DLWDNSBaseSocket *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_delegate);
  objc_storeStrong((id *)&self->_dnsServer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}