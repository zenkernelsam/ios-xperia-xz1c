// -[NWPath systemDNSServers] @ 0x1000357f4
id __cdecl -[NWPath systemDNSServers](NWPath *self, SEL a2)
{
  NSArray *v3; // x19
  NSString *v4; // x20
  void *v5; // x21
  __int64 v6; // x0
  char isKindOfClass; // w8
  void *v8; // x0
  id v9; // x22
  _QWORD v11[4]; // [xsp+8h] [xbp-48h] BYREF

  v11[0] = CFSTR("dn");
  v11[1] = CFSTR("Server");
  v11[2] = CFSTR("A");
  v11[3] = CFSTR("Strings");
  v3 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v11, 4));
  v4 = objc_retainAutoreleasedReturnValue(-[NSArray componentsJoinedByString:](v3, "componentsJoinedByString:", CFSTR("s")));
  v5 = objc_retainAutoreleasedReturnValue(-[NWPath valueForKey:](self, "valueForKey:", v4));
  if ( !v5
    || (v6 = objc_opt_class(&OBJC_CLASS___NSArray),
        isKindOfClass = objc_opt_isKindOfClass(v5, v6),
        v8 = v5,
        (isKindOfClass & 1) == 0) )
  {
    v8 = (void *)__NSArray0__;
  }
  v9 = objc_retain(v8);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v9);
}
