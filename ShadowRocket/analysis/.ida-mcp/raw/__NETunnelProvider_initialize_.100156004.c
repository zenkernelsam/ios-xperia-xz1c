// +[NETunnelProvider initialize] @ 0x100156004 size=0x80
void __cdecl +[NETunnelProvider initialize](id a1, SEL a2)
{
  id v2; // x19
  void *v3; // x20
  __int64 v4; // x0

  if ( (id)objc_opt_class(&OBJC_CLASS___NETunnelProvider) == a1 )
  {
    sub_100161804();
    v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v3 = objc_msgSend(v2, "boolForKey:", CFSTR("group.com.liguangming.DebugLoggingEnabled"));
    objc_release(v2);
    sub_100046034();
    v4 = sub_100156474(v3);
    sub_10016186C(v4);
  }
}