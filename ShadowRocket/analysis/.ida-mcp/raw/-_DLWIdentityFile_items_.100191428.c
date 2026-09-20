// -[DLWIdentityFile items] @ 0x100191428
id __cdecl -[DLWIdentityFile items](DLWIdentityFile *self, SEL a2)
{
  id v2; // x20
  NSString *v3; // x19
  char *v4; // x0
  __int64 v5; // x1
  NSArray *v6; // x22
  char *v7; // x21
  NSString *v8; // x20
  __CFString *v9; // x21
  id v10; // x0
  void *v11; // x23
  NSArray *v12; // x0
  _QWORD v14[2]; // [xsp+8h] [xbp-48h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWIdentityFile file](self, "file"));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithContentsOfFile:encoding:error:](
           &OBJC_CLASS___NSString,
           "stringWithContentsOfFile:encoding:error:",
           v2,
           4,
           0));
  objc_release(v2);
  if ( v3
    && (v4 = (char *)-[NSString rangeOfString:options:](v3, "rangeOfString:options:", CFSTR(":"), 4),
        v4 != (char *)0x7FFFFFFFFFFFFFFFLL) )
  {
    v7 = v4;
    v8 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v3, "substringFromIndex:", &v4[v5]));
    v9 = objc_retainAutoreleasedReturnValue(-[NSString substringToIndex:](v3, "substringToIndex:", v7));
    if ( (unsigned int)-[__CFString isEqualToString:](v9, "isEqualToString:", CFSTR("(null)")) )
    {
      objc_release(v9);
      v9 = &stru_100735290;
    }
    if ( v8 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[NSString stringFromBase64String:](&OBJC_CLASS___NSString, "stringFromBase64String:", v8));
      v11 = v10;
      if ( v10 )
      {
        v14[0] = v9;
        v14[1] = v10;
        v12 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v14, 2));
      }
      else
      {
        v12 = (NSArray *)objc_retain(__NSArray0__);
      }
      v6 = v12;
      objc_release(v11);
    }
    else
    {
      v6 = (NSArray *)objc_retain(__NSArray0__);
    }
    objc_release(v9);
    objc_release(v8);
  }
  else
  {
    v6 = (NSArray *)objc_retain(__NSArray0__);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
