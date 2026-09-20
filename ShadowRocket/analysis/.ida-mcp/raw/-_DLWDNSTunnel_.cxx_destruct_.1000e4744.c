// -[DLWDNSTunnel .cxx_destruct] @ 0x1000e4744 size=0x9c
void __cdecl -[DLWDNSTunnel .cxx_destruct](DLWDNSTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_ipv6Probe, 0);
  objc_storeStrong((id *)&self->_queryScheduler, 0);
  objc_storeStrong((id *)&self->_queries, 0);
  objc_storeStrong((id *)&self->_dnsSockets, 0);
  objc_storeStrong((id *)&self->_alterServers, 0);
  objc_storeStrong((id *)&self->_assignServers, 0);
  objc_storeStrong((id *)&self->_fallbackServers, 0);
  objc_storeStrong((id *)&self->_directServers, 0);
  objc_storeStrong((id *)&self->_systemServers, 0);
  objc_storeStrong((id *)&self->_sentinel, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}