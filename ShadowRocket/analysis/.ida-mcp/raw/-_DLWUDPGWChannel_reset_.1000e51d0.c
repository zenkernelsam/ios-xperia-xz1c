// -[DLWUDPGWChannel reset] @ 0x1000e51d0
void __cdecl -[DLWUDPGWChannel reset](DLWUDPGWChannel *self, SEL a2)
{
  self->_currentId = 0x7FFFFFFFFFFFFFFFLL;
  -[NSMutableIndexSet removeAllIndexes](self->_streamIds, "removeAllIndexes");
}
