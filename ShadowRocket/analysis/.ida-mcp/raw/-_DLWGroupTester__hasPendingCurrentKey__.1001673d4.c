// -[DLWGroupTester _hasPendingCurrentKey:] @ 0x1001673d4
bool __cdecl -[DLWGroupTester _hasPendingCurrentKey:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  NSMutableDictionary *v6; // x22
  void *v7; // x0
  unsigned __int8 v8; // w21
  NSMutableDictionary *v9; // x23
  void *v10; // x24
  NSMutableArray *v11; // x22
  unsigned __int8 v12; // w23

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uppercaseString"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v4));
    if ( v7 )
    {
      objc_release(v7);
      v8 = 0;
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester times](self, "times"));
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", v5));
      objc_release(v10);
      objc_release(v9);
      objc_release(v6);
      if ( v10 )
        goto LABEL_7;
      v11 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
      v12 = (unsigned __int8)-[NSMutableArray containsObject:](v11, "containsObject:", v4);
      objc_release(v11);
      if ( (v12 & 1) != 0 )
      {
        v8 = 1;
        goto LABEL_10;
      }
      if ( !objc_msgSend(v5, "length") )
      {
LABEL_7:
        v8 = 0;
        goto LABEL_10;
      }
      v6 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
      v8 = (unsigned __int8)-[NSMutableDictionary containsObject:](v6, "containsObject:", v5);
    }
    objc_release(v6);
LABEL_10:
    objc_release(v5);
    goto LABEL_11;
  }
  v8 = 0;
LABEL_11:
  objc_release(v4);
  return v8;
}
