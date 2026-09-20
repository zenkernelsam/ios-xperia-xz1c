// -[DLWScriptUtilsBridge ipasn:] @ 0x1001027e0
int __cdecl -[DLWScriptUtilsBridge ipasn:](DLWScriptUtilsBridge *self, SEL a2, id a3)
{
  id v3; // x20
  DLWRuleManager *v4; // x19
  int v5; // w21

  if ( !a3 )
    return 0;
  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v5 = -[DLWRuleManager lookupAsn:](v4, "lookupAsn:", v3);
  objc_release(v3);
  objc_release(v4);
  return v5;
}
