// -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:] @ 0x10003331c
void __cdecl -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](DLWXHTTPSocket *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  DLWXHTTPConfig *v11; // x23
  unsigned int v12; // w24
  void *v13; // x23
  id v14; // x22

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v12 = -[DLWXHTTPConfig httpVersion](v11, "httpVersion");
  objc_release(v11);
  if ( v12 >= 2 )
  {
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "lowercaseString"));
    objc_release(v8);
    v8 = v13;
  }
  v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket headerWithName:value:](self, "headerWithName:value:", v8, v9));
  if ( v14 )
    objc_msgSend(v10, "addObject:", v14);
  objc_release(v14);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
