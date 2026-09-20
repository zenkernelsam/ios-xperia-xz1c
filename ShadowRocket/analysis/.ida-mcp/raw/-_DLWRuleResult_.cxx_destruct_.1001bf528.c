// -[DLWRuleResult .cxx_destruct] @ 0x1001bf528
void __cdecl -[DLWRuleResult .cxx_destruct](DLWRuleResult *self, SEL a2)
{
  objc_storeStrong((id *)&self->_sourceManager, 0);
  objc_storeStrong((id *)&self->_rule, 0);
  objc_storeStrong((id *)&self->_regex, 0);
  objc_storeStrong((id *)&self->_script, 0);
  objc_storeStrong((id *)&self->_name, 0);
  objc_storeStrong(&self->_group, 0);
  objc_storeStrong((id *)&self->_server, 0);
  objc_storeStrong((id *)&self->_url, 0);
  objc_storeStrong((id *)&self->_result, 0);
  objc_storeStrong((id *)&self->_query, 0);
}
