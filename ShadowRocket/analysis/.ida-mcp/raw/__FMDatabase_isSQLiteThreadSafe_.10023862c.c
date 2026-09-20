// +[FMDatabase isSQLiteThreadSafe] @ 0x10023862c
bool __cdecl +[FMDatabase isSQLiteThreadSafe](id a1, SEL a2)
{
  return sqlite3_threadsafe() != 0;
}
