// -[DLWScriptEnvironment build] @ 0x1001b5208
NSString *__cdecl -[DLWScriptEnvironment build](DLWScriptEnvironment *self, SEL a2)
{
  NSBundle *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSBundle objectForInfoDictionaryKey:](v2, "objectForInfoDictionaryKey:", CFSTR("CFBundleVersion")));
  objc_release(v2);
  return (NSString *)objc_autoreleaseReturnValue(v3);
}
