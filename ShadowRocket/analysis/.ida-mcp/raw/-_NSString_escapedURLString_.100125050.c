// -[NSString escapedURLString] @ 0x100125050
id __cdecl -[NSString escapedURLString](NSString *self, SEL a2)
{
  NSString *v4; // x19
  void *v5; // x21
  void *v6; // x20
  id v7; // x21
  NSString *v8; // x19
  NSString *v9; // x22
  id v10; // x20
  _QWORD v11[4]; // [xsp+0h] [xbp-80h] BYREF
  id v12; // [xsp+20h] [xbp-60h]
  NSString *v13; // [xsp+28h] [xbp-58h]
  _QWORD *v14; // [xsp+30h] [xbp-50h]
  const char *v15; // [xsp+38h] [xbp-48h]
  _QWORD v16[3]; // [xsp+40h] [xbp-40h] BYREF
  char v17; // [xsp+58h] [xbp-28h]

  if ( !-[NSString length](self, "length")
    || -[NSString canBeConvertedToEncoding:](self, "canBeConvertedToEncoding:", 1) )
  {
    return objc_autoreleaseReturnValue(objc_retain(self));
  }
  v16[0] = 0;
  v16[1] = v16;
  v16[2] = 0x2020000000LL;
  v17 = 0;
  v4 = objc_retain(self);
  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  v6 = -[NSString length](v4, "length");
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_1001251B4;
  v11[3] = &unk_10071BC00;
  v7 = objc_retain(v5);
  v12 = v7;
  v14 = v16;
  v15 = "\"<>[\\]^`{|}";
  v8 = objc_retain(v4);
  v13 = v8;
  -[NSString enumerateSubstringsInRange:options:usingBlock:](
    v8,
    "enumerateSubstringsInRange:options:usingBlock:",
    0,
    v6,
    2,
    v11);
  v9 = v13;
  v10 = objc_retain(v7);
  objc_release(v9);
  objc_release(v12);
  objc_release(v10);
  objc_release(v8);
  _Block_object_dispose(v16, 8);
  return objc_autoreleaseReturnValue(v10);
}
