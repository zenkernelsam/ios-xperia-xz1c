// -[DLWGroupTester _lookupNextServerId:] @ 0x100165a6c
id __cdecl -[DLWGroupTester _lookupNextServerId:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  NSMutableArray *v6; // x21
  void *v7; // x22
  NSMutableArray *v8; // x21
  id v9; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
    -[NSMutableArray removeObject:](v5, "removeObject:", v4);
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  v7 = -[NSMutableArray count](v6, "count");
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v8, "firstObject"));
    objc_release(v8);
  }
  else
  {
    -[DLWGroupTester setLastServerId:](self, "setLastServerId:", 0);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupServerId](self, "_lookupServerId"));
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}
