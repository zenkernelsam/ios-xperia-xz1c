// -[DLWGroup init] @ 0x10010aa10
DLWGroup *__cdecl -[DLWGroup init](DLWGroup *self, SEL a2)
{
  DLWGroup *v2; // x0
  DLWGroup *v3; // x19
  DLWGroupTester *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWGroup;
  v2 = -[DLWGroup init](&v6, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWGroup setSpeedTest:](v2, "setSpeedTest:", 1);
    v3->_lock._os_unfair_lock_opaque = 0;
    v4 = -[DLWGroupTester initWithGroup:](objc_alloc(&OBJC_CLASS___DLWGroupTester), "initWithGroup:", v3);
    -[DLWGroup setTester:](v3, "setTester:", v4);
    objc_release(v4);
  }
  return v3;
}
