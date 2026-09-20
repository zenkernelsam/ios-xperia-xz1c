// -[FMDatabase getTableSchema:] @ 0x10023c1c8
id __cdecl -[FMDatabase getTableSchema:](FMDatabase *self, SEL a2, id a3)
{
  NSString *v4; // x20
  id v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("pragma table_info('%@')"),
           a3));
  v5 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:](self, "executeQuery:", v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
