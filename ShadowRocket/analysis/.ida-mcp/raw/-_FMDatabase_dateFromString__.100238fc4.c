// -[FMDatabase dateFromString:] @ 0x100238fc4
id __cdecl -[FMDatabase dateFromString:](FMDatabase *self, SEL a2, id a3)
{
  return -[NSDateFormatter dateFromString:](self->_dateFormat, "dateFromString:", a3);
}
