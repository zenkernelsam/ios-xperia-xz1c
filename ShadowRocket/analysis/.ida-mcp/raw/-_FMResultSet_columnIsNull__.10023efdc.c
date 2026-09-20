// -[FMResultSet columnIsNull:] @ 0x10023efdc
bool __cdecl -[FMResultSet columnIsNull:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet columnIndexIsNull:](
           self,
           "columnIndexIsNull:",
           -[FMResultSet columnIndexForName:](self, "columnIndexForName:", a3));
}
