// -[DLWServer obfsHost] @ 0x100069188
id __cdecl -[DLWServer obfsHost](DLWServer *self, SEL a2)
{
  return -[DLWServerObfsParameters host](self->_obfsParameters, "host");
}
