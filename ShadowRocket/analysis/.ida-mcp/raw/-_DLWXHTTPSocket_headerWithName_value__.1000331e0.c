// -[DLWXHTTPSocket headerWithName:value:] @ 0x1000331e0
id __cdecl -[DLWXHTTPSocket headerWithName:value:](DLWXHTTPSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWXHTTPConfig *v8; // x22
  id v9; // x0
  void *v10; // x22
  void *v11; // x21
  void *v12; // x23
  void *v13; // x0
  __int64 v14; // x1
  void *v15; // x24

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( objc_msgSend(v6, "length") && objc_msgSend(v7, "length") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    if ( (unsigned int)-[DLWXHTTPConfig httpVersion](v8, "httpVersion") <= 1 )
      v9 = objc_retain(v6);
    else
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "lowercaseString"));
    v11 = v9;
    objc_release(v8);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "dataUsingEncoding:", 4));
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "dataUsingEncoding:", 4));
    v15 = v13;
    v10 = 0;
    if ( v12 && v13 )
    {
      v10 = (void *)objc_opt_new(&OBJC_CLASS___DLWXHTTPHeader, v14);
      objc_msgSend(v10, "setName:", v12);
      objc_msgSend(v10, "setValue:", v15);
    }
    objc_release(v15);
    objc_release(v12);
    objc_release(v11);
  }
  else
  {
    v10 = 0;
  }
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
