// -[DLWRuleManager allPolicyGroupNames] @ 0x100092590
id __cdecl -[DLWRuleManager allPolicyGroupNames](DLWRuleManager *self, SEL a2)
{
  NSMutableDictionary *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allKeys](v2, "allKeys"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
