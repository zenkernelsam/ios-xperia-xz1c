// -[FMDatabase beginDeferredTransaction] @ 0x10023a91c
bool __cdecl -[FMDatabase beginDeferredTransaction](FMDatabase *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[FMDatabase executeUpdate:](self, "executeUpdate:", CFSTR("begin deferred transaction"));
  if ( v3 )
    self->_isInTransaction = 1;
  return v3;
}
