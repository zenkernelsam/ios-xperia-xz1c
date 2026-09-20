// -[DLWUdpRuleMeta .cxx_destruct] @ 0x1001b5b0c
void __cdecl -[DLWUdpRuleMeta .cxx_destruct](DLWUdpRuleMeta *self, SEL a2)
{
  objc_storeStrong((id *)&self->_lastResult, 0);
  objc_storeStrong((id *)&self->_packet, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_userAgent, 0);
  objc_storeStrong((id *)&self->_domain, 0);
  objc_storeStrong((id *)&self->_protocol, 0);
  objc_storeStrong((id *)&self->_host, 0);
  objc_storeStrong((id *)&self->_srcIP, 0);
  objc_storeStrong((id *)&self->_destIP, 0);
}
