// -[DLWPolicyGroup toString] @ 0x100059f9c
id __cdecl -[DLWPolicyGroup toString](DLWPolicyGroup *self, SEL a2)
{
  void *v3; // x19
  NSString *v4; // x21
  NSString *v5; // x21
  NSUInteger v6; // x22
  NSString *v7; // x21
  NSMutableDictionary *v8; // x20
  id v9; // x19
  _QWORD v11[4]; // [xsp+8h] [xbp-48h] BYREF
  id v12; // [xsp+28h] [xbp-28h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableString, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup type](self, "type"));
  objc_msgSend(v3, "appendFormat:", CFSTR("%@"), v4);
  objc_release(v4);
  if ( -[DLWPolicyGroup isUse](self, "isUse")
    || (v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup regex](self, "regex")),
        v6 = -[NSString length](v5, "length"),
        objc_release(v5),
        !v6) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[NSArray componentsJoinedByString:](self->items, "componentsJoinedByString:", CFSTR(",")));
    objc_msgSend(v3, "appendFormat:", CFSTR(",%@"), v7);
    objc_release(v7);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_10005A0E4;
  v11[3] = &unk_100718398;
  v9 = objc_retain(v3);
  v12 = v9;
  -[NSMutableDictionary enumerateKeysAndObjectsUsingBlock:](v8, "enumerateKeysAndObjectsUsingBlock:", v11);
  objc_release(v8);
  objc_release(v12);
  return objc_autoreleaseReturnValue(v9);
}
