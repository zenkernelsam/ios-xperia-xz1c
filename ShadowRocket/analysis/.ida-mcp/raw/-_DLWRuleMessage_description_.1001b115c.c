// -[DLWRuleMessage description] @ 0x1001b115c
id __cdecl -[DLWRuleMessage description](DLWRuleMessage *self, SEL a2)
{
  __int64 v3; // x21
  NSString *v4; // x19
  NSString *v5; // x20

  v3 = objc_opt_class(self);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleMessage hostname](self, "hostname"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("<%@: hostname:%@>"), v3, v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
