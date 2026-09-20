// -[DLWScriptRocket setDebug:] @ 0x1001b4e04
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptRocket setDebug:](DLWScriptRocket *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  id v4; // x20
  id v5; // x20

  v3 = a3;
  v4 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  objc_msgSend(v4, "setBool:forKey:", v3, CFSTR("group.com.liguangming.DebugLoggingEnabled"));
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  objc_msgSend(v5, "synchronize");
  objc_release(v5);
  sub_100156474(v3);
}
