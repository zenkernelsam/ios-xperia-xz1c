// -[DLWPolicyGroup policyWithHost:] @ 0x10005b560
id __cdecl -[DLWPolicyGroup policyWithHost:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x19
  DLWGroupTester *v5; // x21
  NSString *v6; // x20

  v4 = objc_retain(a3);
  if ( -[DLWPolicyGroup isLoadBalance](self, "isLoadBalance") || -[DLWPolicyGroup isRandom](self, "isRandom") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup tester](self, "tester"));
    v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyWithHost:](v5, "policyWithHost:", v4));
    objc_release(v5);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup policy](self, "policy"));
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
