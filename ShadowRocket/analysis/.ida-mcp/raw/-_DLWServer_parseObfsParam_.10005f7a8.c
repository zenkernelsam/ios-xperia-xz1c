// -[DLWServer parseObfsParam] @ 0x10005f7a8
id __cdecl -[DLWServer parseObfsParam](DLWServer *self, SEL a2)
{
  NSString *v3; // x19
  DLWServerObfsParameters *v4; // x20
  NSString *v5; // x22
  DLWServerObfsParameters *v6; // x20
  NSString *v7; // x22
  NSUInteger v8; // x23
  NSCharacterSet *v9; // x22
  NSArray *v10; // x0
  NSArray *randomHosts; // x8
  NSArray *v12; // x0
  NSArray *v13; // x23
  NSArray *v14; // x0
  NSArray *v15; // x8
  NSCharacterSet *v17; // [xsp+0h] [xbp-40h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParam](self, "obfsParam"));
  v4 = objc_alloc(&OBJC_CLASS___DLWServerObfsParameters);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  v6 = -[DLWServerObfsParameters initWithString:obfs:](v4, "initWithString:obfs:", v3, v5);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerObfsParameters host](v6, "host"));
  v8 = -[NSString length](v7, "length");
  objc_release(v7);
  if ( v8 )
  {
    if ( -[NSString hasPrefix:](v3, "hasPrefix:", CFSTR("{")) && -[NSString hasSuffix:](v3, "hasSuffix:", CFSTR("}")) )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServerObfsParameters host](v6, "host"));
      v17 = v9;
      v10 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v17, 1));
      randomHosts = self->_randomHosts;
      self->_randomHosts = v10;
      v12 = randomHosts;
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(
             +[NSCharacterSet characterSetWithCharactersInString:](
               &OBJC_CLASS___NSCharacterSet,
               "characterSetWithCharactersInString:",
               CFSTR(";,\n\r\t ")));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWServerObfsParameters host](v6, "host"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSArray dlw_componentsSeparatedByCharactersInSet:](v13, "dlw_componentsSeparatedByCharactersInSet:", v9));
      v15 = self->_randomHosts;
      self->_randomHosts = v14;
      objc_release(v15);
      v12 = v13;
    }
    objc_release(v12);
    objc_release(v9);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
