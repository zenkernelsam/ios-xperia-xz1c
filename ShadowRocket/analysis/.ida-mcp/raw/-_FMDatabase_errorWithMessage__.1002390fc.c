// -[FMDatabase errorWithMessage:] @ 0x1002390fc
id __cdecl -[FMDatabase errorWithMessage:](FMDatabase *self, SEL a2, id a3)
{
  NSDictionary *v4; // x20
  NSError *v5; // x19

  v4 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObject:forKey:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObject:forKey:",
           a3,
           NSLocalizedDescriptionKey));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSError errorWithDomain:code:userInfo:](
           &OBJC_CLASS___NSError,
           "errorWithDomain:code:userInfo:",
           CFSTR("FMDatabase"),
           sqlite3_errcode((sqlite3 *)self->_db),
           v4));
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
