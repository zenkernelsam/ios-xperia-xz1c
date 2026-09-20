// -[DLWGroupTester logDescription] @ 0x100164028
id __cdecl -[DLWGroupTester logDescription](DLWGroupTester *self, SEL a2)
{
  DLWPolicyGroup *v3; // x19
  DLWPolicyGroup *v4; // x20
  __CFString *v5; // x21
  DLWGroup *v6; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup name](v4, "name"));
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
    if ( v4 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](v6, "name"));
      objc_release(v6);
    }
    else
    {
      v5 = CFSTR("-");
    }
  }
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
