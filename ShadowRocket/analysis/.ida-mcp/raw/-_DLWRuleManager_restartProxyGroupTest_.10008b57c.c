// -[DLWRuleManager restartProxyGroupTest] @ 0x10008b57c
void __cdecl -[DLWRuleManager restartProxyGroupTest](DLWRuleManager *self, SEL a2)
{
  NSMutableDictionary *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v2, "enumerateKeysAndObjectsUsingBlock:", &stru_10071A2A8);
  objc_release(v2);
}
