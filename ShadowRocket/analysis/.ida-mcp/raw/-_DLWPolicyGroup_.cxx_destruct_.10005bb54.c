// -[DLWPolicyGroup .cxx_destruct] @ 0x10005bb54
void __cdecl -[DLWPolicyGroup .cxx_destruct](DLWPolicyGroup *self, SEL a2)
{
  objc_storeStrong((id *)&self->_parameters, 0);
  objc_storeStrong((id *)&self->_lastItems, 0);
  objc_storeStrong((id *)&self->_tester, 0);
  objc_storeStrong((id *)&self->_policy, 0);
  objc_storeStrong((id *)&self->_type, 0);
  objc_storeStrong((id *)&self->_name, 0);
  objc_storeStrong((id *)&self->items, 0);
}
