// -[FMDatabase stringFromDate:] @ 0x100238fcc
id __cdecl -[FMDatabase stringFromDate:](FMDatabase *self, SEL a2, id a3)
{
  return -[NSDateFormatter stringFromDate:](self->_dateFormat, "stringFromDate:", a3);
}
