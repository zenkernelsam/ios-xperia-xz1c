// -[NSUserDefaults configRuleFileName] @ 0x10003bba0
id __cdecl -[NSUserDefaults configRuleFileName](NSUserDefaults *self, SEL a2)
{
  NSString *v2; // x19
  __CFString *v3; // x20
  __CFString *v4; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults stringForKey:](self, "stringForKey:", CFSTR("group.com.liguangming.CurrentRuleFileName")));
  if ( -[NSString length](v2, "length") )
    v3 = (__CFString *)v2;
  else
    v3 = CFSTR("default.db");
  v4 = objc_retainAutoreleaseReturnValue(v3);
  objc_release(v2);
  return v3;
}
