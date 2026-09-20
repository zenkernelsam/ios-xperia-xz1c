// -[FMDatabase getSchema] @ 0x10023c1bc
id __cdecl -[FMDatabase getSchema](FMDatabase *self, SEL a2)
{
  return -[FMDatabase executeQuery:](
           self,
           "executeQuery:",
           CFSTR("SELECT type, name, tbl_name, rootpage, sql FROM (SELECT * FROM sqlite_master UNION ALL SELECT * FROM sqlite_temp_master) WHERE type != 'meta' AND name NOT LIKE 'sqlite_%' ORDER BY tbl_name, type DESC, name"));
}
