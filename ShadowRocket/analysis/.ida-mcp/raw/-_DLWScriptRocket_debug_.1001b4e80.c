// -[DLWScriptRocket debug] @ 0x1001b4e80
bool __cdecl -[DLWScriptRocket debug](DLWScriptRocket *self, SEL a2)
{
  id v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v3 = (unsigned __int8)objc_msgSend(v2, "boolForKey:", CFSTR("group.com.liguangming.DebugLoggingEnabled"));
  objc_release(v2);
  return v3;
}
