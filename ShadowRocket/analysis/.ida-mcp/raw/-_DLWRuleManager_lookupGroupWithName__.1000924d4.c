// -[DLWRuleManager lookupGroupWithName:] @ 0x1000924d4
id __cdecl -[DLWRuleManager lookupGroupWithName:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableDictionary *v5; // x21
  void *v6; // x22
  NSMutableDictionary *v7; // x21
  void *v8; // x22
  void *v9; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  v6 = -[NSMutableDictionary count](v5, "count");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uppercaseString"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", v8));
    objc_release(v8);
    objc_release(v7);
  }
  else
  {
    v9 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}
