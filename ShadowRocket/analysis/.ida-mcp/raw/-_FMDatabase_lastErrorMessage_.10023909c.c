// -[FMDatabase lastErrorMessage] @ 0x10023909c
id __cdecl -[FMDatabase lastErrorMessage](FMDatabase *self, SEL a2)
{
  return +[NSString stringWithUTF8String:](
           &OBJC_CLASS___NSString,
           "stringWithUTF8String:",
           sqlite3_errmsg((sqlite3 *)self->_db));
}
