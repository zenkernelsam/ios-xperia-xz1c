// -[DLWRuleMessage .cxx_destruct] @ 0x1001b1370
void __cdecl -[DLWRuleMessage .cxx_destruct](DLWRuleMessage *self, SEL a2)
{
  objc_storeStrong((id *)&self->_userAgent, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_sourceIP, 0);
  objc_storeStrong((id *)&self->_processPath, 0);
  objc_storeStrong((id *)&self->_hostname, 0);
  objc_storeStrong((id *)&self->_dnsResult, 0);
}
