// -[FMResultSet bindWithDictionary:] @ 0x10023f350
bool __cdecl -[FMResultSet bindWithDictionary:](FMResultSet *self, SEL a2, id a3)
{
  return -[FMResultSet bindWithArray:orDictionary:orVAList:](self, "bindWithArray:orDictionary:orVAList:", 0, a3, 0);
}
