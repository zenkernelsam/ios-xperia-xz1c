// -[DLWLogicalRule description] @ 0x100174f3c
id __cdecl -[DLWLogicalRule description](DLWLogicalRule *self, SEL a2)
{
  DLWScriptItem *v3; // x19
  DLWScriptItem *v4; // x19
  id v5; // x22
  NSString *v6; // x0
  unsigned int v7; // w0
  const char *v8; // x24
  NSArray *v9; // x21
  NSArray *v10; // x22
  NSString *v11; // x20
  NSArray *v13; // x0
  NSArray *v14; // x21
  NSArray *v15; // x22
  NSUInteger v16; // x23
  NSArray *v17; // x20
  DLWScriptItem *v18; // x21
  __int64 v19; // [xsp+8h] [xbp-38h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule script](self, "script"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem name](v4, "name"));
    v6 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("SCRIPT,%@"), v5, v19);
LABEL_10:
    v11 = objc_retainAutoreleasedReturnValue(v6);
    objc_release(v5);
    goto LABEL_11;
  }
  v7 = -[DLWLogicalRule operator](self, "operator");
  if ( v7 > 0x19 )
    v8 = "ERROR";
  else
    v8 = off_10071CF20[v7];
  if ( !-[DLWLogicalRule isFinal](self, "isFinal") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem componentsJoinedByString:](v4, "componentsJoinedByString:", CFSTR(",")));
    v6 = +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%s,(%@)"), v8, v5);
    goto LABEL_10;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
  if ( -[NSArray count](v9, "count") )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments"));
    v4 = (DLWScriptItem *)objc_retainAutoreleasedReturnValue(-[NSArray objectAtIndexedSubscript:](v10, "objectAtIndexedSubscript:", 0));
    objc_release(v10);
  }
  else
  {
    v4 = (DLWScriptItem *)CFSTR("-");
  }
  objc_release(v9);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule originArguments](self, "originArguments"));
  if ( v13 )
  {
    v14 = v13;
    v15 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule originArguments](self, "originArguments"));
    v16 = -[NSArray count](v15, "count");
    objc_release(v15);
    objc_release(v14);
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule originArguments](self, "originArguments"));
      v18 = (DLWScriptItem *)objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v17, "firstObject"));
      objc_release(v4);
      objc_release(v17);
      v4 = v18;
    }
  }
  v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("(%s,%@)"), v8, v4));
LABEL_11:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v11);
}
