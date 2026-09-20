// -[DLWXHTTPConfig parsePath:] @ 0x1001477c4
void __cdecl -[DLWXHTTPConfig parsePath:](DLWXHTTPConfig *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x0
  void *v6; // x21
  void *v7; // x22
  void *v8; // x21
  void *v9; // x21
  NSString *v10; // x21
  unsigned __int8 v11; // w22
  NSString *v12; // x22
  unsigned __int8 v13; // w23

  v4 = objc_retain(a3);
  v5 = objc_msgSend(v4, "rangeOfString:", CFSTR("?"));
  if ( v5 == (void *)0x7FFFFFFFFFFFFFFFLL )
  {
    -[DLWXHTTPConfig setQuery:](self, "setQuery:", &stru_100735290);
  }
  else
  {
    v6 = v5;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringFromIndex:", v5));
    -[DLWXHTTPConfig setQuery:](self, "setQuery:", v7);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "substringToIndex:", v6));
    objc_release(v4);
    v4 = v8;
  }
  if ( !objc_msgSend(v4, "length") || ((unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("/")) & 1) == 0 )
  {
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(CFSTR("/"), "stringByAppendingString:", v4));
    objc_release(v4);
    v4 = v9;
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionPlacement](self, "sessionPlacement"));
  if ( -[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("path")) )
  {
    v11 = (unsigned __int8)objc_msgSend(v4, "hasSuffix:", CFSTR("/"));
    objc_release(v10);
    if ( (v11 & 1) != 0 )
      goto LABEL_15;
    goto LABEL_12;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqPlacement](self, "seqPlacement"));
  if ( !-[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("path")) )
  {
    objc_release(v12);
    goto LABEL_14;
  }
  v13 = (unsigned __int8)objc_msgSend(v4, "hasSuffix:", CFSTR("/"));
  objc_release(v12);
  objc_release(v10);
  if ( (v13 & 1) == 0 )
  {
LABEL_12:
    v10 = (NSString *)v4;
    v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingString:", CFSTR("/")));
LABEL_14:
    objc_release(v10);
  }
LABEL_15:
  -[DLWXHTTPConfig setPath:](self, "setPath:", v4);
  objc_release(v4);
}
