// -[DLWInterfaceManager init] @ 0x1000373bc
DLWInterfaceManager *__cdecl -[DLWInterfaceManager init](DLWInterfaceManager *self, SEL a2)
{
  __int64 v2; // x1
  DLWInterfaceManager *v3; // x19
  void *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWInterfaceManager;
  v3 = -[DLWInterfaceManager init](&v6, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___DLWNetworkPath, v2);
    -[DLWInterfaceManager setNetworkPath:](v3, "setNetworkPath:", v4);
    objc_release(v4);
  }
  return v3;
}
