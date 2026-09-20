// -[DLWDNSIPv6Probe .cxx_destruct] @ 0x10018c8d4
void __cdecl -[DLWDNSIPv6Probe .cxx_destruct](DLWDNSIPv6Probe *self, SEL a2)
{
  objc_storeStrong((id *)&self->_completions, 0);
  objc_storeStrong((id *)&self->_cacheKey, 0);
  objc_storeStrong((id *)&self->_inFlightKey, 0);
  objc_storeStrong((id *)&self->_activeQuery, 0);
  objc_destroyWeak((id *)&self->_queryDelegate);
  objc_storeStrong((id *)&self->_queue, 0);
}
