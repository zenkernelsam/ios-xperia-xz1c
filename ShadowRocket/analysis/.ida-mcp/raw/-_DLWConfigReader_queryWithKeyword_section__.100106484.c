// -[DLWConfigReader queryWithKeyword:section:] @ 0x100106484
id __cdecl -[DLWConfigReader queryWithKeyword:section:](DLWConfigReader *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  NSString *v8; // x0
  NSString *v9; // x22
  id v10; // x20
  __int64 v12; // [xsp+8h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( v6 && objc_msgSend(v6, "length") )
    v8 = +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE config MATCH('%@* AND section:%@ NOT name:COMMENT') ORDER BY created DESC"),
           v6,
           v7);
  else
    v8 = +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE config MATCH('section:%@ NOT name:COMMENT') ORDER BY created DESC"),
           v7,
           v12);
  v9 = objc_retainAutoreleasedReturnValue(v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader executeQuery:](self, "executeQuery:", v9));
  objc_release(v9);
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v10);
}
