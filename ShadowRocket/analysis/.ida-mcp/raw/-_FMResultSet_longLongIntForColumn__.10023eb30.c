// -[FMResultSet longLongIntForColumn:] @ 0x10023eb30
signed __int64 __cdecl -[FMResultSet longLongIntForColumn:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet longLongIntForColumnIndex:](
           self,
           "longLongIntForColumnIndex:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
