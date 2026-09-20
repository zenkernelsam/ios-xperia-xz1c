// -[DLWScriptStream requestUrlString] @ 0x10011a7e8
id __cdecl -[DLWScriptStream requestUrlString](DLWScriptStream *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x0
  NSString *v5; // x21
  NSString *v6; // x0
  NSString *v7; // x22
  NSString *v8; // x21
  NSString *v9; // x21
  NSString *v10; // x22
  NSString *v11; // x0
  unsigned int v12; // w22
  __int64 v13; // x0
  NSString *v14; // x0
  NSString *v15; // x20
  NSString *v17; // x23
  unsigned __int8 v18; // w24
  NSString *v19; // x21
  unsigned __int16 v20; // w22
  unsigned int v21; // w0
  NSString *v22; // x22
  NSString *v23; // x0
  NSString *v24; // x0
  __int64 v25; // x22
  NSString *v26; // x23
  NSString *v27; // x0
  __int64 v28; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  if ( !-[NSString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
    v5 = v4;
    if ( v4 )
      v6 = objc_retain(v4);
    else
      v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v7 = v6;
    objc_release(v3);
    objc_release(v5);
    v3 = v7;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  objc_release(v8);
  if ( !v8 )
  {
    v12 = -[NSString containsString:](v3, "containsString:", CFSTR(":"));
    v13 = -[DLWScriptStream port](self, "port");
    if ( v12 )
      v14 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]:%hu"), v3, v13);
    else
      v14 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%hu"), v3, v13);
    v11 = objc_retainAutoreleasedReturnValue(v14);
    goto LABEL_16;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  if ( -[NSString hasPrefix:](v9, "hasPrefix:", CFSTR("http://")) )
    goto LABEL_10;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  if ( !-[NSString hasPrefix:](v10, "hasPrefix:", CFSTR("https://")) )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v18 = -[NSString hasPrefix:](v17, "hasPrefix:", CFSTR("/"));
    objc_release(v17);
    objc_release(v10);
    objc_release(v9);
    if ( (v18 & 1) == 0 )
      goto LABEL_11;
    if ( -[NSString containsString:](v3, "containsString:", CFSTR(":")) )
    {
      v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v3));
      objc_release(v3);
      v3 = v19;
    }
    v20 = (unsigned __int16)-[DLWBaseStream flags](self, "flags");
    v21 = -[DLWScriptStream port](self, "port");
    if ( (v20 & 0x800) != 0 )
    {
      if ( v21 == 443 )
      {
        v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v23 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("https://%@%@"), v3, v22);
        goto LABEL_26;
      }
      v28 = -[DLWScriptStream port](self, "port");
      v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      v27 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("https://%@:%hu%@"),
              v3,
              v28,
              v26);
    }
    else
    {
      if ( v21 == 80 )
      {
        v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
        v23 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("http://%@%@"), v3, v22);
LABEL_26:
        v15 = objc_retainAutoreleasedReturnValue(v23);
        v24 = v22;
LABEL_30:
        objc_release(v24);
        goto LABEL_17;
      }
      v25 = -[DLWScriptStream port](self, "port");
      v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      v27 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("http://%@:%hu%@"),
              v3,
              v25,
              v26);
    }
    v15 = objc_retainAutoreleasedReturnValue(v27);
    v24 = v26;
    goto LABEL_30;
  }
  objc_release(v10);
LABEL_10:
  objc_release(v9);
LABEL_11:
  v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
LABEL_16:
  v15 = v11;
LABEL_17:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v15);
}
