// -[DLWCert items] @ 0x10018ff60
id __cdecl -[DLWCert items](DLWCert *self, SEL a2)
{
  id v2; // x20
  NSString *v3; // x19
  char *v4; // x0
  __int64 v5; // x1
  NSArray *v6; // x20
  char *v7; // x20
  NSString *v8; // x21
  NSString *v9; // x22
  _QWORD v11[2]; // [xsp+8h] [xbp-38h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWCert file](self, "file"));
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
    v11[0] = v9;
    v11[1] = v8;
    v6 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v11, 2));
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
