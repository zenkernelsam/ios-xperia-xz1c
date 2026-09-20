// -[DLWScriptEnvironment system] @ 0x1001b51b0
NSString *__cdecl -[DLWScriptEnvironment system](DLWScriptEnvironment *self, SEL a2)
{
  NSProcessInfo *v2; // x19
  unsigned int v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[NSProcessInfo processInfo](&OBJC_CLASS___NSProcessInfo, "processInfo"));
  v3 = -[NSProcessInfo isMacCatalystApp](v2, "isMacCatalystApp");
  objc_release(v2);
  if ( v3 )
    return (NSString *)CFSTR("macOS");
  else
    return (NSString *)CFSTR("iOS");
}
