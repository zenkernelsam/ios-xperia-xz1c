// -[FMDatabase _logLevelString:] @ 0x10023bd4c
id __cdecl -[FMDatabase _logLevelString:](FMDatabase *self, SEL a2, unsigned __int64 a3)
{
  if ( a3 - 1 > 4 )
    return CFSTR("NONE");
  else
    return off_10071EC08[a3 - 1];
}
