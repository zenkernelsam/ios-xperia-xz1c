// -[DLWHTTPRequestMessage setWebResponse:] @ 0x1001b02dc
void __cdecl -[DLWHTTPRequestMessage setWebResponse:](DLWHTTPRequestMessage *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  void *v6; // x21
  void *v7; // x22
  __int64 v8; // x0
  void *v9; // x2
  void *v10; // x21
  __int64 v11; // x0
  void *v12; // x22
  NSData *v13; // x0
  NSData *v14; // x23

  v4 = objc_retain(a3);
  -[DLWScriptHTTPMessage setHasEarlyResponse:](self, "setHasEarlyResponse:", 1);
  -[DLWScriptHTTPMessage setStatus:](self, "setStatus:", 200);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("status")));
  v6 = v5;
  if ( v5 )
    -[DLWScriptHTTPMessage setStatus:](self, "setStatus:", (unsigned __int16)objc_msgSend(v5, "intValue"));
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("headers")));
  objc_release(v6);
  v8 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v7, v8) & 1) != 0 )
    v9 = v7;
  else
    v9 = (void *)__NSDictionary0__;
  -[DLWScriptHTTPMessage setHeaders:](self, "setHeaders:", v9);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("body")));
  objc_release(v7);
  v11 = objc_opt_class(&OBJC_CLASS___NSString);
  if ( (objc_opt_isKindOfClass(v10, v11) & 1) != 0 )
  {
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("body-base64")));
    if ( v12 )
      v13 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v10));
    else
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "dataUsingEncoding:", 4));
    v14 = v13;
    -[DLWScriptHTTPMessage setData:](self, "setData:", v13);
    objc_release(v14);
    objc_release(v12);
  }
  else
  {
    -[DLWScriptHTTPMessage setData:](self, "setData:", 0);
  }
  objc_release(v10);
  objc_release(v4);
}
