// -[DLWXHTTPSocket applyPaddingToPath:headers:] @ 0x1000336e0
void __cdecl -[DLWXHTTPSocket applyPaddingToPath:headers:](DLWXHTTPSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWXHTTPConfig *v8; // x21
  DLWXHTTPRangeConfig *v9; // x23
  void *v10; // x24
  id v11; // x21
  DLWXHTTPConfig *v12; // x23
  DLWXHTTPConfig *v13; // x24
  NSString *v14; // x23
  DLWXHTTPConfig *v15; // x25
  NSString *v16; // x24
  DLWXHTTPConfig *v17; // x26
  NSString *v18; // x25
  id v19; // x24
  id v20; // x26
  void *v21; // x27

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingBytes](v8, "xPaddingBytes"));
  v10 = (void *)-[DLWXHTTPRangeConfig rand](v9, "rand");
  objc_release(v9);
  objc_release(v8);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket paddingValueWithLength:](self, "paddingValueWithLength:", v10));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  LOBYTE(v10) = -[DLWXHTTPConfig xPaddingObfsMode](v12, "xPaddingObfsMode");
  objc_release(v12);
  if ( ((unsigned __int8)v10 & 1) != 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingPlacement](v13, "xPaddingPlacement"));
    objc_release(v13);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingKey](v15, "xPaddingKey"));
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingHeader](v17, "xPaddingHeader"));
    objc_release(v17);
    if ( -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("query")) )
    {
      -[DLWXHTTPSocket addQueryItemWithName:value:toPath:](self, "addQueryItemWithName:value:toPath:", v16, v11, v6);
    }
    else if ( -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("cookie")) )
    {
      -[DLWXHTTPSocket addCookieWithName:value:toHeaders:](self, "addCookieWithName:value:toHeaders:", v16, v11, v7);
    }
    else if ( -[NSString isEqualToString:](v14, "isEqualToString:", CFSTR("header")) )
    {
      -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](self, "addHeaderWithName:value:toHeaders:", v18, v11, v7);
    }
    else
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket rawURLWithPath:](self, "rawURLWithPath:", v6));
      v21 = objc_msgSend(v20, "mutableCopy");
      objc_release(v20);
      -[DLWXHTTPSocket addQueryItemWithName:value:toPath:](self, "addQueryItemWithName:value:toPath:", v16, v11, v21);
      -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](self, "addHeaderWithName:value:toHeaders:", v18, v21, v7);
      objc_release(v21);
    }
    objc_release(v18);
    objc_release(v16);
  }
  else
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket rawURLWithPath:](self, "rawURLWithPath:", v6));
    v14 = (NSString *)objc_msgSend(v19, "mutableCopy");
    objc_release(v19);
    -[DLWXHTTPSocket addQueryItemWithName:value:toPath:](
      self,
      "addQueryItemWithName:value:toPath:",
      CFSTR("x_padding"),
      v11,
      v14);
    -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](
      self,
      "addHeaderWithName:value:toHeaders:",
      CFSTR("Referer"),
      v14,
      v7);
  }
  objc_release(v14);
  objc_release(v11);
  objc_release(v7);
  objc_release(v6);
}
