// -[DLWServerManager init] @ 0x10006bb24
DLWServerManager *__cdecl -[DLWServerManager init](DLWServerManager *self, SEL a2)
{
  DLWServerManager *v2; // x0
  __int64 v3; // x1
  DLWServerManager *v4; // x19
  void *v5; // x20
  __int64 v6; // x1
  void *v7; // x20
  __int64 v8; // x1
  void *v9; // x20
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWServerManager;
  v2 = -[DLWServerManager init](&v11, "init");
  v4 = v2;
  if ( v2 )
  {
    v2->_lock._os_unfair_lock_opaque = 0;
    v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
    -[DLWServerManager setServers:](v4, "setServers:", v5);
    objc_release(v5);
    v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v6);
    -[DLWServerManager setServersTable:](v4, "setServersTable:", v7);
    objc_release(v7);
    v9 = (void *)objc_opt_new(&OBJC_CLASS___DLWSentinel, v8);
    -[DLWServerManager setSentinel:](v4, "setSentinel:", v9);
    objc_release(v9);
    -[DLWServerManager _setupPath](v4, "_setupPath");
    -[DLWServerManager setIsAppExtension:](v4, "setIsAppExtension:", 1);
    -[DLWServerManager _notifyResourcePath](v4, "_notifyResourcePath");
    -[DLWServerManager _readAllServers](v4, "_readAllServers");
    -[DLWServerManager _notify](v4, "_notify");
  }
  return v4;
}
