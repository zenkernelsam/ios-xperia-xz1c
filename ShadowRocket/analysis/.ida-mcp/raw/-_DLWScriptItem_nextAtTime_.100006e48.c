// -[DLWScriptItem nextAtTime] @ 0x100006e48
id __cdecl -[DLWScriptItem nextAtTime](DLWScriptItem *self, SEL a2)
{
  id v2; // x19
  time_t v4; // x0
  tm *v5; // x0
  time_t v6; // [xsp+8h] [xbp-68h] BYREF
  __int64 v7; // [xsp+10h] [xbp-60h] BYREF
  char v8[32]; // [xsp+18h] [xbp-58h] BYREF
  _QWORD v9[3]; // [xsp+38h] [xbp-38h] BYREF
  __int16 v10; // [xsp+50h] [xbp-20h]

  memset(v9, 0, sizeof(v9));
  v10 = 0;
  v7 = 0;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](self, "pattern"));
  cron_parse_expr(objc_msgSend(objc_retainAutorelease(v2), "UTF8String"), v9, &v7);
  objc_release(v2);
  if ( v7 )
    return objc_autoreleaseReturnValue(CFSTR(" - "));
  v4 = time(0);
  v6 = cron_next(v9, v4);
  v5 = localtime(&v6);
  strftime(v8, 0x20u, "%Y-%m-%d %X", v5);
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v8)));
}
