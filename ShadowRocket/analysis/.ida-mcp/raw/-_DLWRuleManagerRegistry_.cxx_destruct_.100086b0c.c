// -[DLWRuleManagerRegistry .cxx_destruct] @ 0x100086b0c
void __cdecl -[DLWRuleManagerRegistry .cxx_destruct](DLWRuleManagerRegistry *self, SEL a2)
{
  objc_storeStrong((id *)&self->_reloadLock, 0);
  objc_storeStrong((id *)&self->_currentManager, 0);
}
