// -[DLWScriptRocket globalRouting] @ 0x1001b4dac
NSString *__cdecl -[DLWScriptRocket globalRouting](DLWScriptRocket *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "stringForKey:", CFSTR("group.com.liguangming.GlobalRoutingMethod")));
  objc_release(v2);
  return (NSString *)objc_autoreleaseReturnValue(v3);
}
