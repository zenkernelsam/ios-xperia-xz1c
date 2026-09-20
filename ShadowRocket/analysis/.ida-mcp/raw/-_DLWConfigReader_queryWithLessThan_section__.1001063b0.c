// -[DLWConfigReader queryWithLessThan:section:] @ 0x1001063b0
id __cdecl -[DLWConfigReader queryWithLessThan:section:](DLWConfigReader *self, SEL a2, signed __int64 a3, id a4)
{
  NSString *v5; // x20
  id v6; // x19

  v5 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE section MATCH('%@ NOT name:COMMENT') AND created < %ld ORDER BY created DESC LIMIT 50"),
           a4,
           a3));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader executeQuery:](self, "executeQuery:", v5));
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
