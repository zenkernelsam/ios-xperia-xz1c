// -[DLWConfigReader queryWithSection:] @ 0x10010654c
id __cdecl -[DLWConfigReader queryWithSection:](DLWConfigReader *self, SEL a2, id a3)
{
  NSString *v4; // x20
  id v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE config MATCH('section:%@ NOT name:COMMENT') ORDER BY created DESC LIMIT 100"),
           a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader executeQuery:](self, "executeQuery:", v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
