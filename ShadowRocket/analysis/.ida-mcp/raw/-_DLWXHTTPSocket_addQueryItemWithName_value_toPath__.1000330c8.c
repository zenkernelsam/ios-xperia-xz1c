// -[DLWXHTTPSocket addQueryItemWithName:value:toPath:] @ 0x1000330c8
void __cdecl -[DLWXHTTPSocket addQueryItemWithName:value:toPath:](DLWXHTTPSocket *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x22
  const __CFString *v11; // x2
  id v12; // x23
  id v13; // x21

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  if ( objc_msgSend(v8, "length") && objc_msgSend(v9, "length") )
  {
    if ( (unsigned int)objc_msgSend(v10, "containsString:", CFSTR("?")) )
      v11 = CFSTR("&");
    else
      v11 = CFSTR("?");
    objc_msgSend(v10, "appendString:", v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket urlEncodedString:](self, "urlEncodedString:", v8));
    objc_msgSend(v10, "appendString:", v12);
    objc_release(v12);
    objc_msgSend(v10, "appendString:", CFSTR("="));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket urlEncodedString:](self, "urlEncodedString:", v9));
    objc_msgSend(v10, "appendString:", v13);
    objc_release(v13);
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
