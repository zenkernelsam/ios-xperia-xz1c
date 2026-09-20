// -[DLWGroupManager dictionary] @ 0x10010c818
id __cdecl -[DLWGroupManager dictionary](DLWGroupManager *self, SEL a2)
{
  __CFString *v3; // x0
  __CFString *v4; // x21
  __CFString *v5; // x19
  NSURL *v6; // x21
  NSString *v7; // x22
  NSMutableArray *v8; // x23
  void *v9; // x22
  NSNumber *v10; // x23
  NSNumber *v11; // x24
  NSNumber *v12; // x25
  NSNumber *v13; // x26
  NSNumber *v14; // x27
  NSDictionary *v15; // x20
  _QWORD v17[7]; // [xsp+8h] [xbp-C8h] BYREF
  _QWORD v18[7]; // [xsp+40h] [xbp-90h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager url](self, "url"));
  v4 = v3;
  if ( !v3 )
    v3 = &stru_100735290;
  v5 = objc_retain(v3);
  objc_release(v4);
  if ( ((unsigned int)-[__CFString hasPrefix:](v5, "hasPrefix:", CFSTR("http://")) & 1) == 0
    && ((unsigned int)-[__CFString hasPrefix:](v5, "hasPrefix:", CFSTR("https://")) & 1) == 0 )
  {
    objc_release(v5);
    v5 = CFSTR("http://www.gstatic.com/generate_204");
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v5));
  v7 = objc_retainAutoreleasedReturnValue(-[NSURL host](v6, "host"));
  objc_release(v7);
  if ( !v7 )
  {
    objc_release(v5);
    v5 = CFSTR("http://www.gstatic.com/generate_204");
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager groups](self, "groups"));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableArray mutableArrayValueForKey:](v8, "mutableArrayValueForKey:", CFSTR("toDictionary")));
  objc_release(v8);
  v18[0] = v9;
  v17[0] = CFSTR("groups");
  v17[1] = CFSTR("index");
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithInteger:](
            &OBJC_CLASS___NSNumber,
            "numberWithInteger:",
            -[DLWGroupManager index](self, "index")));
  v18[1] = v10;
  v17[2] = CFSTR("timeout");
  v11 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithInt:](
            &OBJC_CLASS___NSNumber,
            "numberWithInt:",
            -[DLWGroupManager timeout](self, "timeout")));
  v18[2] = v11;
  v17[3] = CFSTR("interval");
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithInt:](
            &OBJC_CLASS___NSNumber,
            "numberWithInt:",
            -[DLWGroupManager interval](self, "interval")));
  v18[3] = v12;
  v17[4] = CFSTR("tolerance");
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithInt:](
            &OBJC_CLASS___NSNumber,
            "numberWithInt:",
            -[DLWGroupManager tolerance](self, "tolerance")));
  v18[4] = v13;
  v17[5] = CFSTR("enabled");
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithBool:](
            &OBJC_CLASS___NSNumber,
            "numberWithBool:",
            -[DLWGroupManager enabled](self, "enabled")));
  v17[6] = CFSTR("url");
  v18[5] = v14;
  v18[6] = v5;
  v15 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v18,
            v17,
            7));
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v9);
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v15);
}
