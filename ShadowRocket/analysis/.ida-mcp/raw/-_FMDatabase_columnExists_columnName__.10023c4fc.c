// -[FMDatabase columnExists:columnName:] @ 0x10023c4fc
bool __cdecl -[FMDatabase columnExists:columnName:](FMDatabase *self, SEL a2, id a3, id a4)
{
  return -[FMDatabase columnExists:inTableWithName:](self, "columnExists:inTableWithName:", a4, a3);
}
