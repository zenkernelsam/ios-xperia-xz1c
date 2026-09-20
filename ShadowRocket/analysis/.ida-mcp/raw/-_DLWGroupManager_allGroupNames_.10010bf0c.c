// -[DLWGroupManager allGroupNames] @ 0x10010bf0c
id __cdecl -[DLWGroupManager allGroupNames](DLWGroupManager *self, SEL a2)
{
  NSMutableArray *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray mutableArrayValueForKey:](v2, "mutableArrayValueForKey:", CFSTR("name")));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
