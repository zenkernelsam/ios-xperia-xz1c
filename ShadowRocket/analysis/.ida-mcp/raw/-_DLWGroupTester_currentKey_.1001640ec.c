// -[DLWGroupTester currentKey] @ 0x1001640ec
id __cdecl -[DLWGroupTester currentKey](DLWGroupTester *self, SEL a2)
{
  DLWPolicyGroup *v3; // x19
  NSString *v4; // x19
  DLWPolicyGroup *v5; // x21
  NSString *v6; // x0
  NSString *v7; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
    if ( !v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
      v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedItem](v5, "selectedItem"));
LABEL_7:
      v7 = v6;
      objc_release(v5);
      goto LABEL_8;
    }
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastServerId](self, "lastServerId"));
    if ( !v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester group](self, "group"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup selectedServerId](v5, "selectedServerId"));
      goto LABEL_7;
    }
  }
  v4 = objc_retain(v4);
  v7 = v4;
LABEL_8:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
