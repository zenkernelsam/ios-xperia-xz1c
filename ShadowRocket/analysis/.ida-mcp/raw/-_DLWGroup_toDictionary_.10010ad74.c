// -[DLWGroup toDictionary] @ 0x10010ad74
id __cdecl -[DLWGroup toDictionary](DLWGroup *self, SEL a2)
{
  NSString *v3; // x0
  NSString *v4; // x19
  const __CFString *v5; // x8
  NSString *v6; // x0
  NSString *v7; // x20
  const __CFString *v8; // x8
  NSString *v9; // x0
  NSString *v10; // x21
  const __CFString *v11; // x8
  NSArray *v12; // x0
  NSArray *v13; // x23
  NSArray *v14; // x8
  NSNumber *v15; // x24
  NSNumber *v16; // x25
  NSDictionary *v17; // x22
  _QWORD v19[6]; // [xsp+8h] [xbp-A8h] BYREF
  _QWORD v20[6]; // [xsp+38h] [xbp-78h] BYREF

  v19[0] = CFSTR("name");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](self, "name"));
  v4 = v3;
  if ( v3 )
    v5 = (const __CFString *)v3;
  else
    v5 = &stru_100735290;
  v20[0] = v5;
  v19[1] = CFSTR("selected");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](self, "selected"));
  v7 = v6;
  if ( v6 )
    v8 = (const __CFString *)v6;
  else
    v8 = &stru_100735290;
  v20[1] = v8;
  v19[2] = CFSTR("regex");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWGroup regex](self, "regex"));
  v10 = v9;
  if ( v9 )
    v11 = (const __CFString *)v9;
  else
    v11 = &stru_100735290;
  v20[2] = v11;
  v19[3] = CFSTR("items");
  v12 = objc_retainAutoreleasedReturnValue(-[DLWGroup items](self, "items"));
  v13 = v12;
  v14 = (NSArray *)__NSArray0__;
  if ( v12 )
    v14 = v12;
  v20[3] = v14;
  v19[4] = CFSTR("time");
  -[DLWGroup time](self, "time");
  v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
  v20[4] = v15;
  v19[5] = CFSTR("speedTest");
  v16 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithBool:](
            &OBJC_CLASS___NSNumber,
            "numberWithBool:",
            -[DLWGroup speedTest](self, "speedTest")));
  v20[5] = v16;
  v17 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v20,
            v19,
            6));
  objc_release(v16);
  objc_release(v15);
  objc_release(v13);
  objc_release(v10);
  objc_release(v7);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v17);
}
