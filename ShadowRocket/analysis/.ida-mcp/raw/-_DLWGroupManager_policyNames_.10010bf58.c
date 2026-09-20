// -[DLWGroupManager policyNames] @ 0x10010bf58
id __cdecl -[DLWGroupManager policyNames](DLWGroupManager *self, SEL a2)
{
  NSMutableArray *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v3 = objc_retainAutoreleasedReturnValue(
         -[NSMutableArray mutableArrayValueForKeyPath:](
           v2,
           "mutableArrayValueForKeyPath:",
           CFSTR("name.uppercaseString")));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
