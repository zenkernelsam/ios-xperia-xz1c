// -[NETunnelProvider debugMaybeEnable] @ 0x1001560a8 size=0x50
void __cdecl -[NETunnelProvider debugMaybeEnable](NETunnelProvider *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v3 = objc_msgSend(v2, "boolForKey:", CFSTR("group.com.liguangming.DebugLoggingEnabled"));
  objc_release(v2);
  sub_100156474(v3);
}