// +[DLWAmneziaWGJunkManager parseTag:] @ 0x1001548a4
id __cdecl +[DLWAmneziaWGJunkManager parseTag:](id a1, SEL a2, id a3)
{
  id v3; // x19
  NSRegularExpression *v4; // x20
  NSTextCheckingResult *v5; // x21
  AWGTag *v6; // x22
  void *v7; // x0
  __int64 v8; // x1
  void *v9; // x23
  void *v10; // x0
  __int64 v11; // x1
  void *v12; // x23
  NSCharacterSet *v13; // x24
  void *v14; // x25

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSRegularExpression regularExpressionWithPattern:options:error:](
           &OBJC_CLASS___NSRegularExpression,
           "regularExpressionWithPattern:options:error:",
           CFSTR("([a-zA-Z]+)(?:\\s+([^>]+))?>"),
           0,
           0));
  v5 = objc_retainAutoreleasedReturnValue(
         -[NSRegularExpression firstMatchInString:options:range:](
           v4,
           "firstMatchInString:options:range:",
           v3,
           0,
           0,
           objc_msgSend(v3, "length")));
  if ( v5 )
  {
    v6 = objc_alloc_init(&OBJC_CLASS___AWGTag);
    v7 = -[NSTextCheckingResult rangeAtIndex:](v5, "rangeAtIndex:", 1);
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringWithRange:", v7, v8));
    -[AWGTag setName:](v6, "setName:", v9);
    objc_release(v9);
    if ( -[NSTextCheckingResult numberOfRanges](v5, "numberOfRanges") < 3
      || -[NSTextCheckingResult rangeAtIndex:](v5, "rangeAtIndex:", 2) == (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      -[AWGTag setParam:](v6, "setParam:", &stru_100735290);
    }
    else
    {
      v10 = -[NSTextCheckingResult rangeAtIndex:](v5, "rangeAtIndex:", 2);
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "substringWithRange:", v10, v11));
      v13 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet whitespaceCharacterSet](&OBJC_CLASS___NSCharacterSet, "whitespaceCharacterSet"));
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByTrimmingCharactersInSet:", v13));
      -[AWGTag setParam:](v6, "setParam:", v14);
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
    }
  }
  else
  {
    v6 = 0;
  }
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
