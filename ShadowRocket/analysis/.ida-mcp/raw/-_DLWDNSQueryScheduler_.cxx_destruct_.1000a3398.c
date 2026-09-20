// -[DLWDNSQueryScheduler .cxx_destruct] @ 0x1000a3398
void __cdecl -[DLWDNSQueryScheduler .cxx_destruct](DLWDNSQueryScheduler *self, SEL a2)
{
  objc_storeStrong((id *)&self->_queries, 0);
  objc_storeStrong((id *)&self->_timer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}
