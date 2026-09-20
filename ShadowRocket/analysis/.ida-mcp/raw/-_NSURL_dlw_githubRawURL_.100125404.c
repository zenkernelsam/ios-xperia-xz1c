// -[NSURL dlw_githubRawURL] @ 0x100125404
id __cdecl -[NSURL dlw_githubRawURL](NSURL *self, SEL a2)
{
  NSString *v3; // x19
  unsigned __int8 v4; // w21
  NSString *v5; // x19
  unsigned __int8 v6; // w22
  NSString *v7; // x19
  unsigned __int64 v8; // x22
  unsigned int v9; // w24
  unsigned __int64 v10; // x23
  __int64 v11; // x25
  unsigned int v12; // w26
  unsigned int v13; // w0
  unsigned __int64 v14; // x26
  char v15; // w24
  NSString *v16; // x23
  NSString *v17; // x22
  NSURL *v18; // x20
  NSString *v19; // x0
  unsigned __int64 v20; // x24
  NSString *v21; // x0
  NSString *v22; // x22
  NSString *v23; // x23
  NSString *v24; // x0
  NSString *v25; // x24
  NSString *v26; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[NSURL host](self, "host"));
  v4 = -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("github.com"));
  objc_release(v3);
  if ( (v4 & 1) == 0 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[NSURL host](self, "host"));
    v6 = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("gist.github.com"));
    objc_release(v5);
    if ( (v6 & 1) == 0 )
    {
      v18 = objc_retain(self);
      return objc_autoreleaseReturnValue(v18);
    }
  }
  v7 = objc_retainAutoreleasedReturnValue(-[NSURL path](self, "path"));
  if ( !-[NSString length](v7, "length") )
  {
LABEL_11:
    v15 = 0;
    if ( (v4 & 1) == 0 )
      goto LABEL_23;
LABEL_12:
    if ( (v15 & 1) != 0 )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](self, "scheme"));
      v17 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%@://raw.githubusercontent.com%@"),
                v16,
                v7));
      v18 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v17));
      v19 = v17;
      goto LABEL_24;
    }
    v18 = objc_retain(self);
    goto LABEL_26;
  }
  v8 = 0;
  v9 = 0;
  v10 = 0;
  v11 = 0;
  while ( 1 )
  {
    v12 = v9;
    v13 = -[NSString characterAtIndex:](v7, "characterAtIndex:", v8);
    v9 = v13;
    if ( v12 == 47 || v13 != 47 )
    {
      v14 = v10;
      goto LABEL_10;
    }
    ++v11;
    v14 = v8;
    if ( v11 == 4 )
      break;
LABEL_10:
    ++v8;
    v10 = v14;
    if ( v8 >= -[NSString length](v7, "length") )
      goto LABEL_11;
  }
  v20 = v8 - v10;
  v21 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v7, "substringWithRange:", v10, v8 - v10));
  v22 = v21;
  if ( (v4 & 1) == 0 )
  {
    if ( !-[NSString hasSuffix:](v21, "hasSuffix:", CFSTR("/raw")) )
      goto LABEL_21;
    v18 = objc_retain(self);
    v24 = v22;
    goto LABEL_25;
  }
  if ( -[NSString hasSuffix:](v21, "hasSuffix:", CFSTR("/blob")) )
  {
    v23 = objc_retainAutoreleasedReturnValue(
            -[NSString stringByReplacingCharactersInRange:withString:](
              v7,
              "stringByReplacingCharactersInRange:withString:",
              v10,
              v20,
              &stru_100735290));
    objc_release(v7);
    v15 = 1;
    v7 = v23;
    goto LABEL_22;
  }
LABEL_21:
  v15 = 0;
LABEL_22:
  objc_release(v22);
  if ( (v4 & 1) != 0 )
    goto LABEL_12;
LABEL_23:
  v16 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](self, "scheme"));
  v25 = objc_retainAutoreleasedReturnValue(-[NSURL path](self, "path"));
  v26 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%@://gist.githubusercontent.com%@/raw"),
            v16,
            v25));
  v18 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v26));
  objc_release(v26);
  v19 = v25;
LABEL_24:
  objc_release(v19);
  v24 = v16;
LABEL_25:
  objc_release(v24);
LABEL_26:
  objc_release(v7);
  return objc_autoreleaseReturnValue(v18);
}
