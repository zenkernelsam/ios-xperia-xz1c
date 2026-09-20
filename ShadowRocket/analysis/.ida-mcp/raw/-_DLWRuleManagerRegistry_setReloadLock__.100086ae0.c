// -[DLWRuleManagerRegistry setReloadLock:] @ 0x100086ae0
void __cdecl -[DLWRuleManagerRegistry setReloadLock:](DLWRuleManagerRegistry *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_reloadLock, a3);
}
