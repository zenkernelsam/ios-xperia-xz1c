// -[FMDatabase commit] @ 0x10023a8b8
bool __cdecl -[FMDatabase commit](FMDatabase *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[FMDatabase executeUpdate:](self, "executeUpdate:", CFSTR("commit transaction"));
  if ( v3 )
    self->_isInTransaction = 0;
  return v3;
}
