// -[DLWPolicyGroup dealloc] @ 0x100059670
void __cdecl -[DLWPolicyGroup dealloc](DLWPolicyGroup *self, SEL a2)
{
  DLWGroupTester *tester; // x0
  DLWGroupTester *v4; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  tester = self->_tester;
  if ( tester )
  {
    -[DLWGroupTester close](tester, "close");
    v4 = self->_tester;
    self->_tester = 0;
    objc_release(v4);
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWPolicyGroup;
  -[DLWPolicyGroup dealloc](&v5, "dealloc");
}
