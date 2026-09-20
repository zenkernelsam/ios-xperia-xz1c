// -[FMResultSet boolForColumn:] @ 0x10023ebac
bool __cdecl -[FMResultSet boolForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet boolForColumnIndex:](
           self,
           "boolForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
