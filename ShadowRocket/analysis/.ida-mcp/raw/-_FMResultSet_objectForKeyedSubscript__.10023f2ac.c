// -[FMResultSet objectForKeyedSubscript:] @ 0x10023f2ac
// attributes: thunk
id __cdecl -[FMResultSet objectForKeyedSubscript:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet objectForColumn:](self, "objectForColumn:", a3);
}
