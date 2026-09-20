// -[DLWRuleManager allPolicyGroupResults] @ 0x10009273c
id __cdecl -[DLWRuleManager allPolicyGroupResults](DLWRuleManager *self, SEL a2)
{
  void *v3; // x20
  NSMutableDictionary *v4; // x19
  id v5; // x20
  _QWORD v7[4]; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+28h] [xbp-18h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager policyGroups](self, "policyGroups"));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000927E0;
  v7[3] = &unk_10071A2F8;
  v5 = objc_retain(v3);
  v8 = v5;
  -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v4, "enumerateKeysAndObjectsUsingBlock:", v7);
  objc_release(v4);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v5);
}
