// -[DLWGroupTester _serversByPrioritizingKey:servers:] @ 0x1001641e4
id __cdecl -[DLWGroupTester _serversByPrioritizingKey:servers:](DLWGroupTester *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  void *v7; // x21
  __int64 v8; // x22
  void *v9; // x23
  void *v10; // x25
  void *v11; // x26
  void *v12; // x24
  void *v13; // x25
  void *v14; // x26
  unsigned __int8 v15; // w27
  id v16; // x23
  void *v18; // x24

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  if ( objc_msgSend(v6, "count") && objc_msgSend(v5, "length") )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "uppercaseString"));
    if ( !objc_msgSend(v6, "count") )
      goto LABEL_21;
    v8 = 0;
    while ( 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectAtIndexedSubscript:", v8));
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "title"));
      if ( objc_msgSend(v10, "length") )
      {
        v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "title"));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "uppercaseString"));
        objc_release(v11);
      }
      else
      {
        v12 = 0;
      }
      objc_release(v10);
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "uuid"));
      if ( ((unsigned int)objc_msgSend(v13, "isEqualToString:", v5) & 1) != 0 )
        break;
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "uuid"));
      if ( (unsigned int)objc_msgSend(v14, "isEqualToString:", v7) )
      {
        objc_release(v14);
        break;
      }
      if ( objc_msgSend(v12, "length") )
      {
        v15 = (unsigned __int8)objc_msgSend(v12, "isEqualToString:", v7);
        objc_release(v14);
        objc_release(v13);
        if ( (v15 & 1) != 0 )
          goto LABEL_19;
      }
      else
      {
        objc_release(v14);
        objc_release(v13);
      }
      objc_release(v12);
      objc_release(v9);
      if ( ++v8 >= (unsigned __int64)objc_msgSend(v6, "count") )
        goto LABEL_21;
    }
    objc_release(v13);
LABEL_19:
    objc_release(v12);
    objc_release(v9);
    if ( v8 != 0x7FFFFFFFFFFFFFFFLL && v8 )
    {
      v16 = objc_msgSend(v6, "mutableCopy");
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", v8));
      objc_msgSend(v16, "removeObjectAtIndex:", v8);
      objc_msgSend(v16, "insertObject:atIndex:", v18, 0);
      objc_release(v18);
    }
    else
    {
LABEL_21:
      v16 = objc_retain(v6);
    }
    objc_release(v7);
  }
  else
  {
    v16 = objc_retain(v6);
  }
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v16);
}
