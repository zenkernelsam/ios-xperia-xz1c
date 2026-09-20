// +[DLWScriptItem cronScriptWithPath:] @ 0x100004eec
id __cdecl +[DLWScriptItem cronScriptWithPath:](id a1, SEL a2, id a3)
{
  id v3; // x20
  DLWScriptItem *v4; // x19
  NSNumber *v5; // x21
  NSDictionary *v6; // x22
  DLWScriptItem *v7; // x19
  _QWORD v9[3]; // [xsp+8h] [xbp-58h] BYREF
  _QWORD v10[3]; // [xsp+20h] [xbp-40h] BYREF

  v3 = objc_retain(a3);
  v4 = objc_alloc(&OBJC_CLASS___DLWScriptItem);
  v9[0] = CFSTR("type");
  v9[1] = CFSTR("script-path");
  v10[0] = CFSTR("cron");
  v10[1] = v3;
  v9[2] = CFSTR("timeout");
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 30));
  v10[2] = v5;
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           v10,
           v9,
           3));
  objc_release(v3);
  v7 = -[DLWScriptItem initWithDictionary:](v4, "initWithDictionary:", v6);
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v7);
}
