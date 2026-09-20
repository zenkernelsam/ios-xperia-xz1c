// -[FMDatabase hasOpenResultSets] @ 0x100238a4c
bool __cdecl -[FMDatabase hasOpenResultSets](FMDatabase *self, SEL a2)
{
  return -[NSMutableSet count](self->_openResultSets, "count") != 0;
}
