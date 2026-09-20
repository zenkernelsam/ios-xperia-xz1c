// -[DLWHTTPParser hasHopRequest] @ 0x100019c44
bool __cdecl -[DLWHTTPParser hasHopRequest](DLWHTTPParser *self, SEL a2)
{
  return (self->fparser.flags & 0x1405) != 0;
}
