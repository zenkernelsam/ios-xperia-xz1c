// +[FMDatabase sqliteLibVersion] @ 0x1002385ec
id __cdecl +[FMDatabase sqliteLibVersion](id a1, SEL a2)
{
  return +[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%s"), sqlite3_libversion());
}
