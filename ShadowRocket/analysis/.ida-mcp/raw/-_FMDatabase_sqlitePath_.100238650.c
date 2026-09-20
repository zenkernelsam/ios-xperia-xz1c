// -[FMDatabase sqlitePath] @ 0x100238650
const char *__cdecl -[FMDatabase sqlitePath](FMDatabase *self, SEL a2)
{
  NSString *databasePath; // x0

  databasePath = self->_databasePath;
  if ( !databasePath )
    return ":memory:";
  if ( -[NSString length](databasePath, "length") )
    return -[NSString fileSystemRepresentation](self->_databasePath, "fileSystemRepresentation");
  return "";
}
