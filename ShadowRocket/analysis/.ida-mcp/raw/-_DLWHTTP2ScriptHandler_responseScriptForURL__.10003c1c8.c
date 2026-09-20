// -[DLWHTTP2ScriptHandler responseScriptForURL:] @ 0x10003c1c8
id __cdecl -[DLWHTTP2ScriptHandler responseScriptForURL:](DLWHTTP2ScriptHandler *self, SEL a2, id a3)
{
  id v3; // x19
  DLWRuleManager *v4; // x20
  unsigned int v5; // w21
  DLWRuleManager *v6; // x21
  id v7; // x20

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v5 = -[DLWRuleManager scriptingEnable](v4, "scriptingEnable");
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager responseScriptWithURLString:](v6, "responseScriptWithURLString:", v3));
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v7);
}
