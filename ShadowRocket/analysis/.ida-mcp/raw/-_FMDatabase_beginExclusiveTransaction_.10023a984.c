// -[FMDatabase beginExclusiveTransaction] @ 0x10023a984
bool __cdecl -[FMDatabase beginExclusiveTransaction](FMDatabase *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[FMDatabase executeUpdate:](self, "executeUpdate:", CFSTR("begin exclusive transaction"));
  if ( v3 )
    self->_isInTransaction = 1;
  return v3;
}
