// +[DLWRuleResult ruleManagerForResult:] @ 0x10008fa28
id __cdecl +[DLWRuleResult ruleManagerForResult:](id a1, SEL a2, id a3)
{
  void *v3; // x0
  void *v4; // x19
  DLWRuleManager *v5; // x0
  DLWRuleManager *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "sourceManager"));
  v4 = v3;
  if ( v3 )
    v5 = objc_retain(v3);
  else
    v5 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v6 = v5;
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
