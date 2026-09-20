// -[DLWHTTP2ScriptHandler shouldRejectURL:] @ 0x10003bed4
bool __cdecl -[DLWHTTP2ScriptHandler shouldRejectURL:](DLWHTTP2ScriptHandler *self, SEL a2, id a3)
{
  id v3; // x20
  DLWRuleManager *v4; // x21
  id v5; // x19
  unsigned __int8 v6; // w20

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfUrl:](v4, "ruleOfUrl:", v3));
  objc_release(v3);
  objc_release(v4);
  if ( v5 )
    v6 = (unsigned __int8)objc_msgSend(v5, "isReject");
  else
    v6 = 0;
  objc_release(v5);
  return v6;
}
