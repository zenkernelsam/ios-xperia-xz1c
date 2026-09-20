// -[FMResultSet unsignedLongLongIntForColumn:] @ 0x10023eb80
unsigned __int64 __cdecl -[FMResultSet unsignedLongLongIntForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet unsignedLongLongIntForColumnIndex:](
           self,
           "unsignedLongLongIntForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
