// -[DLWPolicyGroup policy] @ 0x10005b4f4
NSString *__cdecl -[DLWPolicyGroup policy](DLWPolicyGroup *self, SEL a2)
{
  DLWGroupTester *v3; // x20
  id v4; // x19

  if ( -[DLWPolicyGroup speedTest](self, "speedTest") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup tester](self, "tester"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policy](v3, "policy"));
    objc_release(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedItem](self, "selectedItem"));
  }
  return (NSString *)objc_autoreleaseReturnValue(v4);
}
