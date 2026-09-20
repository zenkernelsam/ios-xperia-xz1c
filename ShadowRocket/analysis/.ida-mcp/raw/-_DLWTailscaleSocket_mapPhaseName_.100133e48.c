// -[DLWTailscaleSocket mapPhaseName] @ 0x100133e48
const char *__cdecl -[DLWTailscaleSocket mapPhaseName](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int64 mapPhase; // x8

  mapPhase = self->_mapPhase;
  if ( mapPhase > 2 )
    return "unknown";
  else
    return off_10071BFD0[mapPhase];
}
