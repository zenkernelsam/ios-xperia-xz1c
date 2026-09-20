// -[DLWProxyStream proxyShareAuthorizationIsValid:] @ 0x1001937a4
bool __cdecl -[DLWProxyStream proxyShareAuthorizationIsValid:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWProxyStreamDelegate *v5; // x21
  void *v6; // x20
  NSCharacterSet *v7; // x21
  char *v8; // x22
  char *v9; // x24
  char *v10; // x0
  char *v11; // x23
  char *v12; // x24
  bool v13; // w22
  char *v14; // x8
  char *v15; // x23
  unsigned __int8 v16; // w0

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream delegate](self, "delegate"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStreamDelegate proxyShareCredentialToken](v5, "proxyShareCredentialToken"));
  objc_release(v5);
  if ( objc_msgSend(v6, "length") && objc_msgSend(v4, "length") )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet whitespaceCharacterSet](&OBJC_CLASS___NSCharacterSet, "whitespaceCharacterSet"));
    v8 = (char *)objc_msgSend(v4, "length");
    v9 = 0;
    if ( v8 )
    {
      while ( -[NSCharacterSet characterIsMember:](v7, "characterIsMember:", objc_msgSend(v4, "characterAtIndex:", v9)) )
      {
        if ( v8 == ++v9 )
        {
          v9 = v8;
          break;
        }
      }
    }
    v10 = (char *)objc_msgSend(CFSTR("Basic"), "length");
    v11 = &v9[(_QWORD)v10];
    if ( &v9[(_QWORD)v10] >= v8
      || objc_msgSend(v4, "compare:options:range:", CFSTR("Basic"), 1, v9, v10)
      || !-[NSCharacterSet characterIsMember:](v7, "characterIsMember:", objc_msgSend(v4, "characterAtIndex:", v11)) )
    {
      goto LABEL_21;
    }
    while ( ++v11 < v8 )
    {
      v12 = v11;
      if ( !-[NSCharacterSet characterIsMember:](v7, "characterIsMember:", objc_msgSend(v4, "characterAtIndex:", v11)) )
        goto LABEL_15;
    }
    v12 = v8;
LABEL_15:
    v14 = (char *)(v8 - v11);
    if ( v8 < v11 )
      v14 = 0;
    do
    {
      v15 = v14;
      if ( v8 <= v12 )
        break;
      v16 = -[NSCharacterSet characterIsMember:](v7, "characterIsMember:", objc_msgSend(v4, "characterAtIndex:", --v8));
      v14 = v15 - 1;
    }
    while ( (v16 & 1) != 0 );
    if ( objc_msgSend(v6, "length") == v15 )
      v13 = objc_msgSend(v4, "compare:options:range:", v6, 2, v12, v15) == 0;
    else
LABEL_21:
      v13 = 0;
    objc_release(v7);
  }
  else
  {
    v13 = 0;
  }
  objc_release(v6);
  objc_release(v4);
  return v13;
}
