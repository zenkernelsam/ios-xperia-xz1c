// -[DLWServer rawForward] @ 0x100061648
id __cdecl -[DLWServer rawForward](DLWServer *self, SEL a2)
{
  return -[DLWServer forwardAllowingMux:](self, "forwardAllowingMux:", 0);
}
