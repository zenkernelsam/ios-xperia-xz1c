// -[DLWXHTTPSocket applyMetaWithSessionId:sequence:toPath:headers:] @ 0x100033998 size=0x3f8
void __cdecl -[DLWXHTTPSocket applyMetaWithSessionId:sequence:toPath:headers:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  id v13; // x22
  DLWXHTTPConfig *v14; // x24
  unsigned __int8 v15; // w25
  void *v16; // x0
  DLWXHTTPConfig *v17; // x25
  __CFString *v18; // x0
  __CFString *v19; // x26
  __CFString *v20; // x24
  DLWXHTTPConfig *v21; // x26
  __CFString *v22; // x0
  __CFString *v23; // x27
  __CFString *v24; // x25
  DLWXHTTPConfig *v25; // x25
  __CFString *v26; // x0
  __CFString *v27; // x26
  __CFString *v28; // x24
  DLWXHTTPConfig *v29; // x26
  __CFString *v30; // x0
  __CFString *v31; // x27
  __CFString *v32; // x25

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v15 = -[DLWXHTTPConfig xPaddingObfsMode](v14, "xPaddingObfsMode");
  objc_release(v14);
  v16 = objc_msgSend(v10, "length");
  if ( (v15 & 1) != 0 )
  {
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionPlacement](v17, "sessionPlacement"));
      v19 = v18;
      if ( !v18 )
        v18 = CFSTR("path");
      v20 = objc_retain(v18);
      objc_release(v19);
      objc_release(v17);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionKey](v21, "sessionKey"));
      v23 = v22;
      if ( !v22 )
        v22 = CFSTR("x_session");
      v24 = objc_retain(v22);
      objc_release(v23);
      objc_release(v21);
      if ( (unsigned int)-[__CFString isEqualToString:](v20, "isEqualToString:", CFSTR("query")) )
      {
        -[DLWXHTTPSocket addQueryItemWithName:value:toPath:](self, "addQueryItemWithName:value:toPath:", v24, v10, v12);
      }
      else if ( (unsigned int)-[__CFString isEqualToString:](v20, "isEqualToString:", CFSTR("header")) )
      {
        -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](self, "addHeaderWithName:value:toHeaders:", v24, v10, v13);
      }
      else if ( (unsigned int)-[__CFString isEqualToString:](v20, "isEqualToString:", CFSTR("cookie")) )
      {
        -[DLWXHTTPSocket addCookieWithName:value:toHeaders:](self, "addCookieWithName:value:toHeaders:", v24, v10, v13);
      }
      else
      {
        if ( ((unsigned int)objc_msgSend(v12, "hasSuffix:", CFSTR("/")) & 1) == 0 )
          objc_msgSend(v12, "appendString:", CFSTR("/"));
        objc_msgSend(v12, "appendString:", v10);
      }
      objc_release(v24);
      objc_release(v20);
    }
    if ( objc_msgSend(v11, "length") )
    {
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqPlacement](v25, "seqPlacement"));
      v27 = v26;
      if ( !v26 )
        v26 = CFSTR("path");
      v28 = objc_retain(v26);
      objc_release(v27);
      objc_release(v25);
      v29 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqKey](v29, "seqKey"));
      v31 = v30;
      if ( !v30 )
        v30 = CFSTR("x_seq");
      v32 = objc_retain(v30);
      objc_release(v31);
      objc_release(v29);
      if ( (unsigned int)-[__CFString isEqualToString:](v28, "isEqualToString:", CFSTR("query")) )
      {
        -[DLWXHTTPSocket addQueryItemWithName:value:toPath:](self, "addQueryItemWithName:value:toPath:", v32, v11, v12);
      }
      else if ( (unsigned int)-[__CFString isEqualToString:](v28, "isEqualToString:", CFSTR("header")) )
      {
        -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](self, "addHeaderWithName:value:toHeaders:", v32, v11, v13);
      }
      else if ( (unsigned int)-[__CFString isEqualToString:](v28, "isEqualToString:", CFSTR("cookie")) )
      {
        -[DLWXHTTPSocket addCookieWithName:value:toHeaders:](self, "addCookieWithName:value:toHeaders:", v32, v11, v13);
      }
      else
      {
        if ( ((unsigned int)objc_msgSend(v12, "hasSuffix:", CFSTR("/")) & 1) == 0 )
          objc_msgSend(v12, "appendString:", CFSTR("/"));
        objc_msgSend(v12, "appendString:", v11);
      }
      objc_release(v32);
      objc_release(v28);
    }
  }
  else
  {
    if ( v16 )
    {
      if ( ((unsigned int)objc_msgSend(v12, "hasSuffix:", CFSTR("/")) & 1) == 0 )
        objc_msgSend(v12, "appendString:", CFSTR("/"));
      objc_msgSend(v12, "appendString:", v10);
    }
    if ( objc_msgSend(v11, "length") )
    {
      if ( ((unsigned int)objc_msgSend(v12, "hasSuffix:", CFSTR("/")) & 1) == 0 )
        objc_msgSend(v12, "appendString:", CFSTR("/"));
      objc_msgSend(v12, "appendString:", v11);
    }
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}