// -[DLWCertIdentityTask init] @ 0x100169b70
DLWCertIdentityTask *__cdecl -[DLWCertIdentityTask init](DLWCertIdentityTask *self, SEL a2)
{
  __int64 v2; // x1
  DLWCertIdentityTask *v3; // x19
  void *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWCertIdentityTask;
  v3 = -[DLWCertIdentityTask init](&v6, "init");
  if ( v3 )
  {
    v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v2);
    -[DLWCertIdentityTask setItems:](v3, "setItems:", v4);
    objc_release(v4);
  }
  return v3;
}
