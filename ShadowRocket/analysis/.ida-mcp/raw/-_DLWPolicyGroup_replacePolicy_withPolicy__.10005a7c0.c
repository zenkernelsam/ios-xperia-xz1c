// -[DLWPolicyGroup replacePolicy:withPolicy:] @ 0x10005a7c0
bool __cdecl -[DLWPolicyGroup replacePolicy:withPolicy:](DLWPolicyGroup *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSArray *v8; // x23
  void *v9; // x21
  NSString *v10; // x23
  bool v11; // w22
  void *v13; // x24
  __int64 v14; // x24
  void *v15; // x25

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup items](self, "items"));
  v9 = -[NSArray copy](v8, "copy");
  objc_release(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup regex](self, "regex"));
  if ( -[NSString length](v10, "length") || -[DLWPolicyGroup isUse](self, "isUse") )
  {
    v11 = 0;
  }
  else
  {
    v13 = objc_msgSend(v9, "count");
    objc_release(v10);
    if ( !v13 || !objc_msgSend(v9, "count") )
    {
LABEL_11:
      v11 = 0;
      goto LABEL_5;
    }
    v14 = 0;
    while ( 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectAtIndexedSubscript:", v14));
      if ( -[NSString caseInsensitiveCompare:](v10, "caseInsensitiveCompare:", v6) == NSOrderedSame )
        break;
      objc_release(v10);
      if ( ++v14 >= (unsigned __int64)objc_msgSend(v9, "count") )
        goto LABEL_11;
    }
    v15 = objc_msgSend(v9, "mutableCopy");
    objc_msgSend(v15, "setObject:atIndexedSubscript:", v7, v14);
    -[DLWPolicyGroup setItems:](self, "setItems:", v15);
    objc_release(v15);
    v11 = 1;
  }
  objc_release(v10);
LABEL_5:
  objc_release(v9);
  objc_release(v7);
  objc_release(v6);
  return v11;
}
