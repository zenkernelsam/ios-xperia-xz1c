// -[DLWHTTP2ProxyRequest applyHTTPMessage:] @ 0x1000f975c
void __cdecl -[DLWHTTP2ProxyRequest applyHTTPMessage:](DLWHTTP2ProxyRequest *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  void *v6; // x21
  NSString *v7; // x22
  unsigned __int8 v8; // w23
  void *v9; // x22
  NSString *v10; // x23
  unsigned __int8 v11; // w24
  void *v12; // x23
  void *v13; // x24
  void *v14; // x23
  _QWORD v15[5]; // [xsp+8h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "headerFields"));
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_1000F9900;
  v15[3] = &unk_10071B840;
  v15[4] = self;
  objc_msgSend(v5, "enumerateKeysAndObjectsUsingBlock:", v15);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "URL"));
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest path](self, "path"));
    v8 = (unsigned __int8)objc_msgSend(v6, "isEqualToString:", v7);
    objc_release(v7);
    if ( (v8 & 1) == 0 )
      -[DLWHTTP2ProxyRequest setPath:](self, "setPath:", v6);
  }
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "valueForHeaderField:", CFSTR("Host")));
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest authority](self, "authority"));
    v11 = (unsigned __int8)objc_msgSend(v9, "isEqualToString:", v10);
    objc_release(v10);
    if ( (v11 & 1) == 0 )
      -[DLWHTTP2ProxyRequest setAuthority:](self, "setAuthority:", v9);
  }
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
  v13 = objc_msgSend(v12, "length");
  objc_release(v12);
  if ( v13 )
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "body"));
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", v14);
    objc_release(v14);
  }
  objc_release(v9);
  objc_release(v6);
  objc_release(v4);
}
