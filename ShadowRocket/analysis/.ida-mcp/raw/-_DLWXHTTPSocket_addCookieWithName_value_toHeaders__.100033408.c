// -[DLWXHTTPSocket addCookieWithName:value:toHeaders:] @ 0x100033408
void __cdecl -[DLWXHTTPSocket addCookieWithName:value:toHeaders:](DLWXHTTPSocket *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x22
  NSString *v11; // x23

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  if ( objc_msgSend(v8, "length") && objc_msgSend(v9, "length") )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@=%@"), v8, v9));
    -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](
      self,
      "addHeaderWithName:value:toHeaders:",
      CFSTR("Cookie"),
      v11,
      v10);
    objc_release(v11);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
