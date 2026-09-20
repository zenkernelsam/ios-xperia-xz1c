// -[FMDatabase issueCommand:forTable:] @ 0x10023b5c8
bool __cdecl -[FMDatabase issueCommand:forTable:](FMDatabase *self, SEL a2, id a3, id a4)
{
  id v6; // x22
  NSString *v7; // x19

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("INSERT INTO %1$@(%1$@) VALUES (?)"),
           a4));
  LOBYTE(self) = -[FMDatabase executeUpdate:](self, "executeUpdate:", v7, v6);
  objc_release(v6);
  objc_release(v7);
  return (char)self;
}
