// -[DLWGroupManager replaceGroup:with:] @ 0x10010c6c4
void __cdecl -[DLWGroupManager replaceGroup:with:](DLWGroupManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  void *v8; // x22
  void *v9; // x23
  void *v10; // x22
  void *v11; // x23
  NSMutableArray *v12; // x22
  unsigned __int8 v13; // w23
  NSMutableArray *v14; // x0
  NSMutableArray *v15; // x22
  void *v16; // x23

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "selected"));
  v9 = objc_msgSend(v8, "length");
  objc_release(v8);
  if ( !v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "items"));
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "firstObject"));
    objc_msgSend(v7, "setSelected:", v11);
    objc_release(v11);
    objc_release(v10);
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v13 = (unsigned __int8)-[NSMutableArray containsObject:](v12, "containsObject:", v6);
  objc_release(v12);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v15 = v14;
  if ( (v13 & 1) == 0 )
  {
    -[NSMutableArray addObject:](v14, "addObject:", v7);
    goto LABEL_7;
  }
  v16 = -[NSMutableArray indexOfObject:](v14, "indexOfObject:", v6);
  objc_release(v15);
  if ( v16 != (void *)0x7FFFFFFFFFFFFFFFLL )
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
    -[NSMutableArray setObject:atIndexedSubscript:](v15, "setObject:atIndexedSubscript:", v7, v16);
LABEL_7:
    objc_release(v15);
    -[DLWGroupManager synchronize](self, "synchronize");
  }
  objc_release(v7);
  objc_release(v6);
}
