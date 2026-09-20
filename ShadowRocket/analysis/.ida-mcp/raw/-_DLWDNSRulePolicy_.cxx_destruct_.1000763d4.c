// -[DLWDNSRulePolicy .cxx_destruct] @ 0x1000763d4
void __cdecl -[DLWDNSRulePolicy .cxx_destruct](DLWDNSRulePolicy *self, SEL a2)
{
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong(&self->_group, 0);
  objc_storeStrong((id *)&self->_name, 0);
}
