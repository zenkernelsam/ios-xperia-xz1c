// -[DLWGroupManager addGroup:] @ 0x10010c548
void __cdecl -[DLWGroupManager addGroup:](DLWGroupManager *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  void *v6; // x22
  void *v7; // x21
  void *v8; // x22
  NSMutableArray *v9; // x21
  unsigned __int8 v10; // w22
  NSMutableArray *v11; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "selected"));
  v6 = objc_msgSend(v5, "length");
  objc_release(v5);
  if ( !v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "items"));
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "firstObject"));
    objc_msgSend(v4, "setSelected:", v8);
    objc_release(v8);
    objc_release(v7);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v10 = (unsigned __int8)-[NSMutableArray containsObject:](v9, "containsObject:", v4);
  objc_release(v9);
  if ( (v10 & 1) == 0 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
    -[NSMutableArray addObject:](v11, "addObject:", v4);
    objc_release(v11);
    -[DLWGroupManager synchronize](self, "synchronize");
  }
  objc_release(v4);
}
