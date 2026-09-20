// -[DLWAnyTLSPadding schemeToString] @ 0x10004872c
id __cdecl -[DLWAnyTLSPadding schemeToString](DLWAnyTLSPadding *self, SEL a2)
{
  void *v3; // x20
  NSDictionary *v4; // x19
  id v5; // x20
  void *v6; // x19
  _QWORD v8[4]; // [xsp+8h] [xbp-38h] BYREF
  id v9; // [xsp+28h] [xbp-18h]

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding scheme](self, "scheme"));
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_1000487FC;
  v8[3] = &unk_100718398;
  v9 = v3;
  v5 = objc_retain(v3);
  -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v4, "enumerateKeysAndObjectsUsingBlock:", v8);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "componentsJoinedByString:", CFSTR("\n")));
  objc_release(v9);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
