// -[DLWLoggingReader queryWithKeyword:] @ 0x1001b3f50
id __cdecl -[DLWLoggingReader queryWithKeyword:](DLWLoggingReader *self, SEL a2, id a3)
{
  NSString *v4; // x20
  id v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE logging MATCH('%@') ORDER BY docid DESC LIMIT 100"),
           a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLoggingReader executeQuery:](self, "executeQuery:", v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
