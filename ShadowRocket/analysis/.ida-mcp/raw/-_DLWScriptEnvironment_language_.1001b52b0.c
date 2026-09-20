// -[DLWScriptEnvironment language] @ 0x1001b52b0
NSString *__cdecl -[DLWScriptEnvironment language](DLWScriptEnvironment *self, SEL a2)
{
  NSLocale *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSLocale currentLocale](&OBJC_CLASS___NSLocale, "currentLocale"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSLocale languageCode](v2, "languageCode"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
