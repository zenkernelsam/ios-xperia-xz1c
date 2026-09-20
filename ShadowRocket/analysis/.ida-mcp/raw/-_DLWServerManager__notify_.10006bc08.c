// -[DLWServerManager _notify] @ 0x10006bc08
void __cdecl -[DLWServerManager _notify](DLWServerManager *self, SEL a2)
{
  NSNotificationCenter *v3; // x20
  NSNotificationCenter *v4; // x20
  id v5; // x20

  if ( !-[DLWServerManager isAppExtension](self, "isAppExtension") )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
    -[NSNotificationCenter addObserver:selector:name:object:](
      v3,
      "addObserver:selector:name:object:",
      self,
      "silentSynchronize",
      CFSTR("UIApplicationDidEnterBackgroundNotification"),
      0);
    objc_release(v3);
    v4 = objc_retainAutoreleasedReturnValue(+[NSNotificationCenter defaultCenter](&OBJC_CLASS___NSNotificationCenter, "defaultCenter"));
    -[NSNotificationCenter addObserver:selector:name:object:](
      v4,
      "addObserver:selector:name:object:",
      self,
      "silentSynchronize",
      CFSTR("UIApplicationWillResignActiveNotification"),
      0);
    objc_release(v4);
    v5 = objc_alloc_init((Class)&OBJC_CLASS___NSOperationQueue);
    -[DLWServerManager setQueue:](self, "setQueue:", v5);
    objc_release(v5);
  }
}
