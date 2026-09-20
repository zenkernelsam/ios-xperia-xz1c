// -[DLWRuleManager reloadPolicyGroups] @ 0x1000926b8
void __cdecl -[DLWRuleManager reloadPolicyGroups](DLWRuleManager *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  NSMutableDictionary *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  v4 = -[NSMutableDictionary count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
    -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v5, "enumerateKeysAndObjectsUsingBlock:", &stru_10071A328);
    objc_release(v5);
  }
}
