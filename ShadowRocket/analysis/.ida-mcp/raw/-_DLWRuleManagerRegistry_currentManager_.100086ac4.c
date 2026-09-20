// -[DLWRuleManagerRegistry currentManager] @ 0x100086ac4
DLWRuleManager *__cdecl -[DLWRuleManagerRegistry currentManager](DLWRuleManagerRegistry *self, SEL a2)
{
  return (DLWRuleManager *)objc_getProperty(self, a2, 16, 1);
}
