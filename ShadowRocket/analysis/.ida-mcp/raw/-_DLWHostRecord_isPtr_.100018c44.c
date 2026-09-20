// -[DLWHostRecord isPtr] @ 0x100018c44
bool __cdecl -[DLWHostRecord isPtr](DLWHostRecord *self, SEL a2)
{
  return (-[DLWHostRecord type](self, "type") & 0xFFFFFFCF) == 1;
}
