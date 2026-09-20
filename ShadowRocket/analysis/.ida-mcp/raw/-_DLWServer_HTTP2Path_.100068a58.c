// -[DLWServer HTTP2Path] @ 0x100068a58
id __cdecl -[DLWServer HTTP2Path](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x20
  id v4; // x21
  unsigned int v5; // w22
  NSDictionary *v6; // x0
  NSDictionary *v7; // x20
  __CFString *v8; // x19
  NSString *v9; // x20
  unsigned int v10; // w21
  __CFString *v11; // x20
  __CFString *v12; // x0
  _BYTE *v14; // x0
  void *v15; // x0
  __CFString *v16; // x20
  void *v17; // x21
  NSString *v18; // x0

  if ( !-[DLWServer supportsPlugin](self, "supportsPlugin") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    v10 = (unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v9);
    objc_release(v9);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer path](self, "path"));
    if ( v10 )
      goto LABEL_5;
LABEL_10:
    if ( !-[__CFString length](v8, "length") )
    {
      objc_release(v8);
      v8 = CFSTR("/");
    }
    v12 = objc_retain(v8);
    v8 = v12;
    goto LABEL_13;
  }
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("mode")));
  v5 = (unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v4);
  objc_release(v4);
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v7 = v6;
  if ( !v5 )
  {
    v8 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("path")));
    objc_release(v7);
    goto LABEL_10;
  }
  v8 = (__CFString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("serviceName")));
  objc_release(v7);
LABEL_5:
  if ( v8
    && -[__CFString length](v8, "length")
    && ((unsigned int)-[__CFString isEqualToString:](v8, "isEqualToString:", CFSTR("/")) & 1) == 0 )
  {
    if ( ((unsigned int)-[__CFString hasPrefix:](v8, "hasPrefix:", CFSTR("/")) & 1) != 0 )
    {
      v14 = -[__CFString rangeOfString:options:](v8, "rangeOfString:options:", CFSTR("/"), 4);
      if ( v14 )
      {
        v15 = -[__CFString rangeOfString:options:range:](
                v8,
                "rangeOfString:options:range:",
                CFSTR("|"),
                0,
                v14,
                (_BYTE *)-[__CFString length](v8, "length") - v14);
        if ( v15 != (void *)0x7FFFFFFFFFFFFFFFLL )
        {
          v16 = objc_retainAutoreleasedReturnValue(-[__CFString substringToIndex:](v8, "substringToIndex:", v15));
          objc_release(v8);
          v8 = v16;
        }
        v12 = objc_retainAutoreleasedReturnValue(-[__CFString escapedURLPath](v8, "escapedURLPath"));
LABEL_13:
        v11 = v12;
        goto LABEL_14;
      }
      v17 = objc_retainAutoreleasedReturnValue(-[__CFString escapedURLPath](v8, "escapedURLPath"));
      v18 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("/%@"), v17);
    }
    else
    {
      v17 = objc_retainAutoreleasedReturnValue(-[__CFString escapedURLPath](v8, "escapedURLPath"));
      v18 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("/%@/Tun"), v17);
    }
    v11 = objc_retainAutoreleasedReturnValue(v18);
    objc_release(v17);
    goto LABEL_14;
  }
  v11 = CFSTR("//Tun");
LABEL_14:
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
