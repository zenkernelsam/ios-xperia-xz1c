// -[FMResultSet dataNoCopyForColumn:] @ 0x10023eed0
id __cdecl -[FMResultSet dataNoCopyForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet dataNoCopyForColumnIndex:](
           self,
           "dataNoCopyForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
