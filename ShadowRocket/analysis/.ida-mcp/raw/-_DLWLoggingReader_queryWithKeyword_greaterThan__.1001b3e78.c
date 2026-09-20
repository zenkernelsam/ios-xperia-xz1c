// -[DLWLoggingReader queryWithKeyword:greaterThan:] @ 0x1001b3e78
id __cdecl -[DLWLoggingReader queryWithKeyword:greaterThan:](DLWLoggingReader *self, SEL a2, id a3, signed __int64 a4)
{
  NSString *v5; // x20
  id v6; // x19

  v5 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("WHERE logging MATCH('%@') AND docid > %ld ORDER BY docid ASC LIMIT 20"),
           a3,
           a4));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWLoggingReader executeQuery:](self, "executeQuery:", v5));
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
