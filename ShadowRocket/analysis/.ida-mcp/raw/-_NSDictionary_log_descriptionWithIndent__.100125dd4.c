// -[NSDictionary log_descriptionWithIndent:] @ 0x100125dd4
id __cdecl -[NSDictionary log_descriptionWithIndent:](NSDictionary *self, SEL a2, unsigned __int64 a3)
{
  void *v5; // x21
  void *v6; // x22
  void *v7; // x23
  id v8; // x22
  id v9; // x21
  void *v10; // x19
  id v11; // x20
  _QWORD v13[4]; // [xsp+10h] [xbp-90h] BYREF
  id v14; // [xsp+30h] [xbp-70h]
  id v15; // [xsp+38h] [xbp-68h]
  _QWORD *v16; // [xsp+40h] [xbp-60h]
  unsigned __int64 v17; // [xsp+48h] [xbp-58h]
  _QWORD v18[4]; // [xsp+50h] [xbp-50h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  if ( a3 )
  {
    v6 = calloc(1u, a3 + 1);
    memset(v6, 9, a3);
    v7 = objc_msgSend(
           objc_alloc((Class)&OBJC_CLASS___NSString),
           "initWithBytesNoCopy:length:encoding:freeWhenDone:",
           v6,
           a3,
           4,
           1);
  }
  else
  {
    v7 = 0;
  }
  objc_msgSend(v5, "appendString:", CFSTR("{\n"));
  v18[0] = 0;
  v18[1] = v18;
  v18[2] = 0x2020000000LL;
  v18[3] = 0;
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_100125F78;
  v13[3] = &unk_10071BC50;
  v16 = v18;
  v17 = a3;
  v8 = objc_retain(v5);
  v14 = v8;
  v9 = objc_retain(v7);
  v15 = v9;
  -[NSDictionary enumerateKeysAndObjectsUsingBlock:](self, "enumerateKeysAndObjectsUsingBlock:", v13);
  if ( a3 )
    objc_msgSend(v8, "appendFormat:", CFSTR("\n%@}"), v9);
  else
    objc_msgSend(v8, "appendString:", CFSTR("\n}"));
  v10 = v15;
  v11 = objc_retain(v8);
  objc_release(v10);
  objc_release(v14);
  objc_release(v11);
  _Block_object_dispose(v18, 8);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v11);
}
