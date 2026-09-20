// -[FMDatabase rollback] @ 0x10023a888
bool __cdecl -[FMDatabase rollback](FMDatabase *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[FMDatabase executeUpdate:](self, "executeUpdate:", CFSTR("rollback transaction"));
  if ( v3 )
    self->_isInTransaction = 0;
  return v3;
}
