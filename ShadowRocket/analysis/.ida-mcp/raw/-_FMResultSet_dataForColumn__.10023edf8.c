// -[FMResultSet dataForColumn:] @ 0x10023edf8
id __cdecl -[FMResultSet dataForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet dataForColumnIndex:](
           self,
           "dataForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
