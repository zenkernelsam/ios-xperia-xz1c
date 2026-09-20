// -[DLWGroupManager removeGroup:] @ 0x10010c638
void __cdecl -[DLWGroupManager removeGroup:](DLWGroupManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21
  unsigned int v6; // w22
  NSMutableArray *v7; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v6 = (unsigned int)-[NSMutableArray containsObject:](v5, "containsObject:", v4);
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
    -[NSMutableArray removeObject:](v7, "removeObject:", v4);
    objc_release(v7);
    -[DLWGroupManager synchronize](self, "synchronize");
  }
  objc_release(v4);
}
