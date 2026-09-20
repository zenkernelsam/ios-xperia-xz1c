// -[FMDatabase databaseExists] @ 0x100239060
bool __cdecl -[FMDatabase databaseExists](FMDatabase *self, SEL a2)
{
  bool isOpen; // w19

  isOpen = self->_isOpen;
  if ( !isOpen )
    NSLog(&CFSTR("The FMDatabase %@ is not open.").isa, a2, self);
  return isOpen;
}
