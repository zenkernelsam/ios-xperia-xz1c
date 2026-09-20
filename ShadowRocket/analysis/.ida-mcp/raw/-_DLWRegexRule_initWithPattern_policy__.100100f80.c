// -[DLWRegexRule initWithPattern:policy:] @ 0x100100f80
DLWRegexRule *__cdecl -[DLWRegexRule initWithPattern:policy:](DLWRegexRule *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  DLWRegexRule *v8; // x21
  __int64 v9; // x0
  NSString *v10; // x22
  NSString *v11; // x23
  DLWRegexRule *v12; // x22
  NSRegularExpression *v14; // x22
  __int64 v15; // x23
  NSString *v16; // x24
  unsigned __int8 v17; // w25
  __int64 v18; // [xsp+8h] [xbp-68h] BYREF
  _BYTE v19[4]; // [xsp+14h] [xbp-5Ch] BYREF
  _BYTE v20[8]; // [xsp+18h] [xbp-58h] BYREF
  objc_super v21; // [xsp+20h] [xbp-50h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v21.receiver = self;
  v21.super_class = (Class)&OBJC_CLASS___DLWRegexRule;
  v8 = -[DLWRegexRule init](&v21, "init");
  if ( !v8 )
    goto LABEL_9;
  v9 = pcre_compile(objc_msgSend(objc_retainAutorelease(v6), "UTF8String"), 0, v20, v19, 0);
  v8->re = (real_pcre *)v9;
  if ( v9 )
  {
    v8->extra = (pcre_extra *)pcre_study(v9, 0, v20);
  }
  else
  {
    v18 = 0;
    v14 = objc_retainAutoreleasedReturnValue(
            +[NSRegularExpression regularExpressionWithPattern:options:error:](
              &OBJC_CLASS___NSRegularExpression,
              "regularExpressionWithPattern:options:error:",
              v6,
              0,
              &v18));
    v15 = v18;
    -[DLWRegexRule setRegex:](v8, "setRegex:", v14);
    objc_release(v14);
    if ( v15 )
    {
      v12 = 0;
      goto LABEL_10;
    }
  }
  -[DLWRegexRule setPattern:](v8, "setPattern:", v6);
  -[DLWRegexRule setPolicy:](v8, "setPolicy:", v7);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule policy](v8, "policy"));
  if ( !-[NSString isEqualToString:](v10, "isEqualToString:", CFSTR("302")) )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule policy](v8, "policy"));
    if ( !-[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("307")) )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWRegexRule policy](v8, "policy"));
      v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("HEADER"));
      objc_release(v16);
      objc_release(v11);
      objc_release(v10);
      if ( (v17 & 1) == 0 )
        goto LABEL_9;
      goto LABEL_8;
    }
    objc_release(v11);
  }
  objc_release(v10);
LABEL_8:
  -[DLWRegexRule setIsRewrite:](v8, "setIsRewrite:", 1);
LABEL_9:
  v12 = objc_retain(v8);
LABEL_10:
  objc_release(v7);
  objc_release(v6);
  objc_release(v8);
  return v12;
}
