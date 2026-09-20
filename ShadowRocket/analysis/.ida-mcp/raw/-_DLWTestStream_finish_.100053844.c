// -[DLWTestStream finish] @ 0x100053844
void __cdecl -[DLWTestStream finish](DLWTestStream *self, SEL a2)
{
  DLWTestStream *closingSelfRetain; // x8

  closingSelfRetain = self->_closingSelfRetain;
  self->_closingSelfRetain = 0;
  objc_release(closingSelfRetain);
}
