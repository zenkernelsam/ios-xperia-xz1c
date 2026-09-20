// -[DLWPolicyGroup init] @ 0x1000595f8
DLWPolicyGroup *__cdecl -[DLWPolicyGroup init](DLWPolicyGroup *self, SEL a2)
{
  DLWPolicyGroup *v2; // x0
  DLWPolicyGroup *v3; // x19
  DLWGroupTester *v4; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWPolicyGroup;
  v2 = -[DLWPolicyGroup init](&v6, "init");
  v3 = v2;
  if ( v2 )
  {
    v2->_lock._os_unfair_lock_opaque = 0;
    v4 = -[DLWGroupTester initWithPolicyGroup:](objc_alloc(&OBJC_CLASS___DLWGroupTester), "initWithPolicyGroup:", v2);
    -[DLWPolicyGroup setTester:](v3, "setTester:", v4);
    objc_release(v4);
  }
  return v3;
}
