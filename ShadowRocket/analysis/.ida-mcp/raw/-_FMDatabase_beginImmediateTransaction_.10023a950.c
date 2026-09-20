// -[FMDatabase beginImmediateTransaction] @ 0x10023a950
bool __cdecl -[FMDatabase beginImmediateTransaction](FMDatabase *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[FMDatabase executeUpdate:](self, "executeUpdate:", CFSTR("begin immediate transaction"));
  if ( v3 )
    self->_isInTransaction = 1;
  return v3;
}
