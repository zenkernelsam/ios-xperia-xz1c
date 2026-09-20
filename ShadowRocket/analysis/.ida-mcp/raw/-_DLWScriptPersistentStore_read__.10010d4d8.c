// -[DLWScriptPersistentStore read:] @ 0x10010d4d8
id __cdecl -[DLWScriptPersistentStore read:](DLWScriptPersistentStore *self, SEL a2, id a3)
{
  NSString *v4; // x20
  NSUserDefaults *v5; // x19
  NSString *v6; // x21

  v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("js.%@"), a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptPersistentStore userDefaults](self, "userDefaults"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSUserDefaults stringForKey:](v5, "stringForKey:", v4));
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
