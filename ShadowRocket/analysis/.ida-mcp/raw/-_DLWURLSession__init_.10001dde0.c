// -[DLWURLSession _init] @ 0x10001dde0 size=0x88
id __cdecl -[DLWURLSession _init](DLWURLSession *self, SEL a2)
{
  DLWURLSession *v2; // x19
  dispatch_semaphore_t v3; // x0
  OS_dispatch_semaphore *lock; // x8
  NSURLSession *v5; // x0
  NSURLSession *ephemeralSession; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWURLSession;
  v2 = -[DLWURLSession init](&v8, "init");
  if ( v2 )
  {
    v3 = dispatch_semaphore_create(1);
    lock = v2->_lock;
    v2->_lock = (OS_dispatch_semaphore *)v3;
    objc_release(lock);
    v5 = (NSURLSession *)objc_retainAutoreleasedReturnValue(-[DLWURLSession _createEphemeralSession](v2, "_createEphemeralSession"));
    ephemeralSession = v2->_ephemeralSession;
    v2->_ephemeralSession = v5;
    objc_release(ephemeralSession);
    -[DLWURLSession _registerNotifications](v2, "_registerNotifications");
  }
  return v2;
}