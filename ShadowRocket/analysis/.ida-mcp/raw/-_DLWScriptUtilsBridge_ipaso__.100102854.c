// -[DLWScriptUtilsBridge ipaso:] @ 0x100102854
id __cdecl -[DLWScriptUtilsBridge ipaso:](DLWScriptUtilsBridge *self, SEL a2, id a3)
{
  id v3; // x20
  DLWRuleManager *v4; // x21
  __CFString *v5; // x19

  if ( a3 )
  {
    v3 = objc_retain(a3);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v5 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupAso:](v4, "lookupAso:", v3));
    objc_release(v3);
    objc_release(v4);
  }
  else
  {
    v5 = &stru_100735290;
  }
  return objc_autoreleaseReturnValue(v5);
}
