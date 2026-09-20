// -[NSString dlw_httpHeaderItem] @ 0x10005dd5c
id __cdecl -[NSString dlw_httpHeaderItem](NSString *self, SEL a2)
{
  NSCharacterSet *v3; // x20
  NSString *v4; // x19
  NSCharacterSet *v5; // x21
  id v6; // x20
  NSString *v7; // x0
  NSString *v8; // x21

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet whitespaceAndNewlineCharacterSet](
           &OBJC_CLASS___NSCharacterSet,
           "whitespaceAndNewlineCharacterSet"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](self, "stringByTrimmingCharactersInSet:", v3));
  objc_release(v3);
  if ( -[NSString length](v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet newlineCharacterSet](&OBJC_CLASS___NSCharacterSet, "newlineCharacterSet"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSString dlw_componentsSeparatedByCharactersInSet:](v4, "dlw_componentsSeparatedByCharactersInSet:", v5));
    objc_release(v5);
    if ( objc_msgSend(v6, "count") == (void *)1 )
      v7 = objc_retain(v4);
    else
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "componentsJoinedByString:", &stru_100735290));
    v8 = v7;
    objc_release(v6);
  }
  else
  {
    v8 = objc_retain(v4);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}
