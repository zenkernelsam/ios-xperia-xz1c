// +[DLWMessageChannel dataWithMessage:channel:] @ 0x100155c38
id __cdecl +[DLWMessageChannel dataWithMessage:channel:](id a1, SEL a2, id a3, id a4)
{
  __CFString *v5; // x19
  id v6; // x20
  NSNumber *v7; // x0
  NSNumber *v8; // x21
  const __CFString *v9; // x9
  NSUUID *v10; // x22
  NSString *v11; // x23
  NSNumber *v12; // x24
  NSDictionary *v13; // x25
  id v14; // x21
  _QWORD v16[5]; // [xsp+8h] [xbp-98h] BYREF
  _QWORD v17[5]; // [xsp+30h] [xbp-70h] BYREF

  if ( !a3 )
    return objc_autoreleaseReturnValue(0);
  v16[0] = CFSTR("version");
  v5 = (__CFString *)objc_retain(a4);
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 1));
  v8 = v7;
  v9 = &stru_100735290;
  if ( v5 )
    v9 = v5;
  v17[0] = v7;
  v17[1] = v9;
  v16[1] = CFSTR("channel");
  v16[2] = CFSTR("identifier");
  v10 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
  v11 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v10, "UUIDString"));
  v17[2] = v11;
  v16[3] = CFSTR("timestamp");
  v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:", CFAbsoluteTimeGetCurrent()));
  v16[4] = CFSTR("payload");
  v17[3] = v12;
  v17[4] = v6;
  v13 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v17,
            v16,
            5));
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  objc_release(v8);
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSKeyedArchiver safe_archivedDataWithRootObject:](
            &OBJC_CLASS___NSKeyedArchiver,
            "safe_archivedDataWithRootObject:",
            v13));
  objc_release(v5);
  objc_release(v6);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v14);
}
