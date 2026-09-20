// -[DLWScriptEnvironment version] @ 0x1001b525c
NSString *__cdecl -[DLWScriptEnvironment version](DLWScriptEnvironment *self, SEL a2)
{
  NSBundle *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSBundle objectForInfoDictionaryKey:](v2, "objectForInfoDictionaryKey:", CFSTR("CFBundleShortVersionString")));
  objc_release(v2);
  return (NSString *)objc_autoreleaseReturnValue(v3);
}
