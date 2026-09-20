// -[DLWGroupManager selectedGroup] @ 0x10010bfa4
id __cdecl -[DLWGroupManager selectedGroup](DLWGroupManager *self, SEL a2)
{
  void *v3; // x19
  unsigned __int64 v4; // x20
  NSMutableArray *v5; // x21
  void *v6; // x22
  NSMutableArray *v7; // x20
  void *v8; // x0

  if ( -[DLWGroupManager index](self, "index") == 0x7FFFFFFFFFFFFFFFLL )
  {
    v3 = 0;
  }
  else
  {
    if ( -[DLWGroupManager index](self, "index") < 0
      || (v4 = -[DLWGroupManager index](self, "index"),
          v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups")),
          v6 = -[NSMutableArray count](v5, "count"),
          objc_release(v5),
          v4 >= (unsigned __int64)v6) )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
      v8 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v7, "firstObject"));
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
      v8 = objc_retainAutoreleasedReturnValue(
             -[NSMutableArray objectAtIndexedSubscript:](
               v7,
               "objectAtIndexedSubscript:",
               -[DLWGroupManager index](self, "index")));
    }
    v3 = v8;
    objc_release(v7);
  }
  return objc_autoreleaseReturnValue(v3);
}
